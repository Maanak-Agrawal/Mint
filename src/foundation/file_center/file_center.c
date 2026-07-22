#include"file_center/file_center.h"
#include"file_center/asset_storage.h"
#include "file_center/config.h"
#include"file_center/log.h"
#include"file_center/loaders/file.h"
#include"file_center/loaders/config.h"
#include"file_center/loaders/image.h"
#include"file_center/loaders/shader.h"
#include"file_center/loaders/mesh.h"
#include"data_structures/array.h"
#include"data_structures/string.h"
#include "platform/file.h"
#include"util/path.h"
#include <stdatomic.h>
#include<stdint.h>
#include<string.h>


struct File_Center
{
    #ifdef DEBUG
        // Per-Asset_Type lists of registered handles and their last-seen File_Info.
        Array* swappable_files_info[ASSET_TYPE_COUNT];
    #endif

    Asset_Storage resources;
    
    // These could be refactored into a asset storage array (similar to swappable_files). Not sure if its worth due to calling sight complexity.
    Asset_Storage configs;
    Asset_Storage images;
    Asset_Storage shaders;
    Asset_Storage meshes;
};

static File_Center file_center;
File_Center* fc;

/*
 *  Shared entry guards for loaders. Logs and returns NULL / false on failure.
 *  fc_path_key also interns the canonical path key used by the registries.
 */
static b8 fc_ready(const char* caller)
{
    if (fc == NULL)
    {
        FILE_CENTER_ERROR("%c: File Center is not initialized", caller);
        return false;
    }
    return true;
}

static b8 fc_path_ok(const char* caller, const char* path, const char* label)
{
    if (path == NULL || path[0] == '\0')
    {
        FILE_CENTER_ERROR("%c: %c is NULL or empty", caller, label);
        return false;
    }
    return true;
}

static String_View* fc_path_key(const char* caller, const char* path)
{
    if (!fc_ready(caller) || !fc_path_ok(caller, path, "path"))
    {
        return NULL;
    }

    String_View* key = path_intern_key(path_from_cstr(path));
    if (key == NULL)
    {
        FILE_CENTER_ERROR("%c: failed to intern path key", caller);
        return NULL;
    }
    FILE_CENTER_TRACE("%c: path key '%c'", caller, key->chars);
    return key;
}

/*
 *  Copy search-dir String_Views into interned storage so they outlive the
 *  temporary boot Config (yyjson doc) that produced them.
 *  Destroys `dirs` (may be NULL). Returns NULL if dirs is NULL/empty/failed.
 */
static Array* fc_own_search_dirs(Array* dirs)
{
    if (dirs == NULL)
    {
        return NULL;
    }

    Array* owned = arr_create_reserve(String_View, Array_Value, dirs->length > 0 ? dirs->length : 1);
    if (owned == NULL)
    {
        array_destroy(dirs);
        return NULL;
    }

    for (u64 i = 0; i < dirs->length; i++)
    {
        String_View* sv = (String_View*)array_get(dirs, i);
        if (sv == NULL || sv->chars == NULL || sv->length == 0)
        {
            continue;
        }
        String_View* interned = path_intern_key(*sv);
        if (interned == NULL)
        {
            FILE_CENTER_ERROR("file_center_init: failed to intern search directory");
            continue;
        }
        array_push(owned, interned);
    }

    array_destroy(dirs);
    if (owned->length == 0)
    {
        array_destroy(owned);
        return NULL;
    }
    return owned;
}

void file_center_init(const char* config_path)
{
    FILE_CENTER_INFO("Initializing File Center");

    file_center = (File_Center){
        .resources = asset_storage_create(32, "File", NULL),
    };
    fc = &file_center;

    Mint_File_Handle* boot_file = fc_file_load(config_path, FILE_READ);
    if (boot_file == NULL)
    {
        FILE_CENTER_ERROR("Failed to open File Center config '%c'", config_path);
        return;
    }

    Config_Code code = (Config_Code){0};
    Config* config = config_load(*boot_file, &memory_context.persistent_heap_generic, &code);
    if (config == NULL || code != CONFIG_OK)
    {
        FILE_CENTER_ERROR("Failed to load config from '%c'", config_path);
        return;
    }

    Array* config_paths = fc_own_search_dirs(config_get_string_array(config, "config_paths"));
    Array* image_paths = fc_own_search_dirs(config_get_string_array(config, "image_paths"));
    Array* mesh_paths = fc_own_search_dirs(config_get_string_array(config, "mesh_paths"));
    Array* shader_paths = fc_own_search_dirs(config_get_string_array(config, "shader_paths"));

    // NULL search dirs → loaders expect CWD-relative / absolute paths as given.
    file_center.configs = asset_storage_create(32, "Config", config_paths);
    file_center.images = asset_storage_create(32, "Image", image_paths);
    file_center.shaders = asset_storage_create(32, "Shader", shader_paths);
    file_center.meshes = asset_storage_create(32, "Mesh", mesh_paths);

    config_destroy(config);
    fc_config_load(config_path);
    FILE_CENTER_INFO("Finished Initialization of File Center");
}

void file_center_shutdown()
{
    if (fc == NULL)
    {
        FILE_CENTER_WARNING("file_center_shutdown: File Center is not initialized");
        return;
    }

    FILE_CENTER_INFO("Shutting down File Center");

    asset_storage_destroy(&file_center.meshes, fc_mesh_destroy);
    asset_storage_destroy(&file_center.shaders, fc_shader_destroy);
    asset_storage_destroy(&file_center.images, fc_image_destroy);
    asset_storage_destroy(&file_center.configs, fc_config_destroy);
    asset_storage_destroy(&file_center.resources, fc_file_destroy);

    for (u64 i = 0; i < ASSET_TYPE_COUNT; i++)
    {
        if (file_center.swappable_files_info[i] != NULL)
        {
            array_destroy(file_center.swappable_files_info[i]);
        }
    }

    file_center = (File_Center){0};
    fc = NULL;

    FILE_CENTER_INFO("File Center shutdown complete");
}

Mint_File_Handle* fc_file_load(const char* path, File_Mode mode)
{
    String_View* key = fc_path_key("fc_file_load", path);
    if (key == NULL)
    {
        return NULL;
    }

    Mint_File_Handle* existing = (Mint_File_Handle*)asset_storage_get(&file_center.resources, key);
    if (existing != NULL)
    {
        if (existing->mode != mode)
        {
            FILE_CENTER_ERROR(
                "fc_file_load: '%c' already open with different mode",
                key->chars
            );
            return NULL;
        }
        FILE_CENTER_TRACE("fc_file_load: cache hit '%c'", key->chars);
        return existing;
    }

    return (Mint_File_Handle*)asset_storage_get_or_load(&file_center.resources, key, fc_make_file, (void*)(uintptr_t)mode);
}

Config* fc_config_load(const char* path)
{
    String_View* key = fc_path_key("fc_config_load", path);
    if (key == NULL)
    {
        return NULL;
    }

    return (Config*)asset_storage_get_or_load(&file_center.configs, key, fc_make_config, NULL);
}

Image* image_load(const char* path)
{
    String_View* key = fc_path_key("image_load", path);
    if (key == NULL)
    {
        return NULL;
    }

    return (Image*)asset_storage_get_or_load(&file_center.images, key, fc_make_image, NULL);
}

Shader* shader_load(const char* vertex_path, const char* fragment_path)
{
    if (!fc_ready("shader_load") ||
        !fc_path_ok("shader_load", vertex_path, "vertex_path") ||
        !fc_path_ok("shader_load", fragment_path, "fragment_path"))
    {
        return NULL;
    }

    String_View* key = fc_shader_cache_key(vertex_path, fragment_path);
    if (key == NULL)
    {
        FILE_CENTER_ERROR("shader_load: failed to build cache key");
        return NULL;
    }

    Shader_Load_Ctx ctx = {
        .vertex_path = vertex_path,
        .fragment_path = fragment_path,
        .search_directories = file_center.shaders.search_directories,
    };
    return (Shader*)asset_storage_get_or_load(&file_center.shaders, key, fc_make_shader, &ctx);
}

Mesh* mesh_load(const char* path)
{
    String_View* key = fc_path_key("mesh_load", path);
    if (key == NULL)
    {
        return NULL;
    }

    return (Mesh*)asset_storage_get_or_load(&file_center.meshes, key, fc_make_mesh, NULL);
}

#ifdef DEBUG
static Asset_Storage* hotswap_storage_for_type(Asset_Type type)
{
    switch (type)
    {
        case ASSET_TYPE_CONFIG: return &file_center.configs;
        case ASSET_TYPE_IMAGE:  return &file_center.images;
        case ASSET_TYPE_MESH:   return &file_center.meshes;
        case ASSET_TYPE_SHADER: return &file_center.shaders;
        default:                return NULL;
    }
}

/*
 *  Stat via search-dir resolve; keep caller/cache key in File_Info.path.
 */
static b8 hotswap_file_info_resolved(Asset_Storage* storage, String_View* caller_path, File_Info* out_info)
{
    Asset_Resolved resolved = asset_storage_resolve(storage, caller_path);
    if (resolved.resolved == NULL || resolved.resolved->chars == NULL)
    {
        return false;
    }

    File_Info info = file_info(resolved.resolved->chars);
    if (!info.exists)
    {
        return false;
    }

    String_View* key = path_intern_key(*caller_path);
    if (key == NULL)
    {
        return false;
    }

    info.path = key->chars;
    *out_info = info;
    return true;
}

static void hotswap_update_info_preserve_path(File_Info* stored, const File_Info* current)
{
    const char* path = stored->path;
    *stored = *current;
    stored->path = path;
}
#endif

void hotswap_register(String_View* path, Asset_Type type)
{
    #ifndef DEBUG
        FILE_CENTER_WARNING("hotswap_register: hot reload is not enabled. To enable, compile with DEBUG flag, or define macro DEBUG.");
        return;
    #endif    
    #ifdef DEBUG

    if (!fc_ready("hotswap_register") || type < 0 || type >= ASSET_TYPE_COUNT)
    {
        FILE_CENTER_ERROR("hotswap_register: invalid asset type");
        return;
    }

    if (path == NULL || path->chars == NULL || path->length == 0)
    {
        FILE_CENTER_WARNING("hotswap_register: path is NULL or empty");
        return;
    }

    if (type == ASSET_TYPE_SHADER)
    {
        FILE_CENTER_ERROR("hotswap_register: shaders are not supported by hotswap_register. Use hotswap_register_shader instead.");
        return;
    }

    Asset_Storage* storage = hotswap_storage_for_type(type);
    if (storage == NULL)
    {
        FILE_CENTER_ERROR("hotswap_register: invalid asset type");
        return;
    }

    Array* asset_files_info = file_center.swappable_files_info[type];
    if (asset_files_info == NULL)
    {
        file_center.swappable_files_info[type] = arr_create_reserve(File_Info, Array_Value, 4);
        asset_files_info = file_center.swappable_files_info[type];
    }

    File_Info info = {0};
    if (!hotswap_file_info_resolved(storage, path, &info))
    {
        FILE_CENTER_ERROR("hotswap_register: failed to resolve path '%sv'", *path);
        return;
    }

    if (!array_contains(asset_files_info, &info))
    {
        array_push(asset_files_info, &info);
    }
    else
    {
        FILE_CENTER_WARNING("hotswap_register: asset is already registered");
        return;
    }

    switch(type)
    {
        case ASSET_TYPE_CONFIG:
            fc_config_load(path->chars)->dirty = false;
            break;
        case ASSET_TYPE_IMAGE:
            image_load(path->chars)->dirty = false;
            break;
        case ASSET_TYPE_MESH:
            mesh_load(path->chars)->dirty = false;
            break;
        default:
            FILE_CENTER_ERROR("hotswap_register: invalid asset type");
            return;
    }    

    #endif
}

void hotswap_register_shader(String_View *vertex_path, String_View *fragment_path)
{
    #ifndef DEBUG
        FILE_CENTER_WARNING("hotswap_register_shader: hot reload is not enabled. To enable, compile with DEBUG flag, or define macro DEBUG.");
        return;
    #endif    
    #ifdef DEBUG

    if (!fc_ready("hotswap_register_shader"))
    {
        FILE_CENTER_ERROR("hotswap_register_shader: file center is not ready");
        return;
    }

    if (vertex_path == NULL || vertex_path->chars == NULL || vertex_path->length == 0 || fragment_path == NULL || fragment_path->chars == NULL || fragment_path->length == 0)
    {
        FILE_CENTER_WARNING("hotswap_register_shader:_shader vertex_path or fragment_path is NULL or empty");
        return;
    }

    Array* shader_files_info = file_center.swappable_files_info[ASSET_TYPE_SHADER];
    if (shader_files_info == NULL)
    {
        file_center.swappable_files_info[ASSET_TYPE_SHADER] = arr_create_reserve(File_Info, Array_Value, 4);
        shader_files_info = file_center.swappable_files_info[ASSET_TYPE_SHADER];
    }

    File_Info info = {0};
    if (!hotswap_file_info_resolved(&file_center.shaders, vertex_path, &info))
    {
        FILE_CENTER_ERROR("hotswap_register_shader: failed to resolve vertex path '%sv'", *vertex_path);
        return;
    }
    if (!array_contains(shader_files_info, &info))
    {
        array_push(shader_files_info, &info);
    }
    else
    {
        FILE_CENTER_WARNING("hotswap_register_shader: vertex_file is already registered");
    }    

    if (!hotswap_file_info_resolved(&file_center.shaders, fragment_path, &info))
    {
        FILE_CENTER_ERROR("hotswap_register_shader: failed to resolve fragment path '%sv'", *fragment_path);
        return;
    }
    if (!array_contains(shader_files_info, &info))
    {
        array_push(shader_files_info, &info);
    }
    else
    {
        FILE_CENTER_WARNING("hotswap_register_shader: fragment_file is already registered");
    }
    
    shader_load(vertex_path->chars, fragment_path->chars)->dirty = false;
    #endif
}

// Internal helper used in hotswap_check to check if a shader has been modified (since they have specialties)
#ifdef DEBUG
void hotswap_check_shader()
{
    Array* asset_files_info = file_center.swappable_files_info[ASSET_TYPE_SHADER];
    if (asset_files_info == NULL || asset_files_info->length == 0)
    {
        return;
    }

    u64 n = asset_files_info->length;
    Arena* scratch = memory_context.scratch_arena;
    u64 mark = scratch->pos;
    File_Info* current = arallocate_n(scratch, File_Info, n, MINT_ALLOCATION_NONE);
    if (current == NULL)
    {
        FILE_CENTER_ERROR("hotswap_check_shader: failed to allocate current file infos");
        return;
    }

    // One OS stat per registered path — resolve under shader_paths, then reuse below.
    for (u64 i = 0; i < n; i++)
    {
        File_Info* stored = (File_Info*)array_get(asset_files_info, i);
        String_View key = path_from_cstr(stored->path);
        Asset_Resolved resolved = asset_storage_resolve(&file_center.shaders, &key);
        if (resolved.resolved == NULL || resolved.resolved->chars == NULL)
        {
            current[i] = *stored;
            continue;
        }
        current[i] = file_info(resolved.resolved->chars);
    }

    for (u64 i = 0; i < n; i++)
    {
        File_Info* stored1 = (File_Info*)array_get(asset_files_info, i);
        for (u64 j = 0; j < n; j++)
        {
            if (i == j)
            {
                continue;
            }

            File_Info* stored2 = (File_Info*)array_get(asset_files_info, j);
            Shader* asset = asset_storage_get(&file_center.shaders, fc_shader_cache_key(stored1->path, stored2->path));
            if (asset == NULL)
            {
                continue;
            }

            if (current[i].last_write > stored1->last_write || current[j].last_write > stored2->last_write)
            {
                asset->dirty = true;
            }
        }
    }

    for (u64 i = 0; i < n; i++)
    {
        File_Info* stored = (File_Info*)array_get(asset_files_info, i);
        hotswap_update_info_preserve_path(stored, &current[i]);
    }

    arena_popto(scratch, mark);
}

// Internal helper used in hotswap_check to check if a non-shader asset has been modified
void hotswap_check_generic(const Asset_Type type)
{
    Array* asset_files_info = file_center.swappable_files_info[type];
    if (asset_files_info == NULL)
    {
        return;
    }

    Asset_Storage* storage = hotswap_storage_for_type(type);
    if (storage == NULL)
    {
        return;
    }

    for (u64 j = 0; j < asset_files_info->length; j++)
    {
        File_Info* info = (File_Info*)array_get(asset_files_info, j);
        void* asset = NULL;
        switch(type)
        {
            case ASSET_TYPE_CONFIG:
                asset = fc_config_load(info->path);
                ((Config*)asset)->dirty = false;
                break;
            case ASSET_TYPE_IMAGE:
                asset = image_load(info->path);
                ((Image*)asset)->dirty = false;
                break;
            case ASSET_TYPE_MESH:
                asset = mesh_load(info->path);
                ((Mesh*)asset)->dirty = false;
                break;
            default:
                FILE_CENTER_ERROR("hotswap_check: invalid asset type");
                break;
        }
    
        String_View key = path_from_cstr(info->path);
        Asset_Resolved resolved = asset_storage_resolve(storage, &key);
        if (resolved.resolved == NULL || resolved.resolved->chars == NULL)
        {
            continue;
        }

        File_Info new_info = file_info(resolved.resolved->chars);
        if (new_info.last_write > info->last_write)
        {
            switch(type)
            {
                case ASSET_TYPE_CONFIG:
                    ((Config*)asset)->dirty = true;
                    break;
                case ASSET_TYPE_IMAGE:
                    ((Image*)asset)->dirty = true;
                    break;
                case ASSET_TYPE_MESH:
                    ((Mesh*)asset)->dirty = true;
                    break;
                default:
                    FILE_CENTER_ERROR("hotswap_check: invalid asset type");
                    break;
            }
        }

        hotswap_update_info_preserve_path(info, &new_info);
    }
}
#endif

void hotswap_check()
{
    #ifndef DEBUG
        FILE_CENTER_WARNING("hotswap_check: hot reload is not enabled. To enable, compile with DEBUG flag, or define macro DEBUG.");
        return;
    #endif    
    #ifdef DEBUG

    for (u64 i = 0; i < ASSET_TYPE_COUNT; i++)
    {
        if (i == ASSET_TYPE_SHADER)
        {
            hotswap_check_shader();
        }
        else
        {
            hotswap_check_generic(i);
        }
    }

    #endif
}
