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
#include<stdint.h>
#include<string.h>

struct File_Center
{
    // Parsed in from file_center.json config. Will be SV -> SV (file type -> search directory that should be recursively searched for files of that type).
    Array* swappable_files;
    Asset_Storage resources;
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
        .swappable_files = arr_create_reserve(Mint_File_Handle, Array_Reference, 32),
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

void hotswap_register(Mint_File_Handle* file)
{
    (void)file;
    FILE_CENTER_WARNING("hotswap_register: hot reload is not implemented yet");
}
