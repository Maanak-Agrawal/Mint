#include"file_center/hotswap/hotswap.h"
#include"file_center/file_center.h"
#include"file_center/internal/file_center_priv.h"
#include"file_center/asset_storage.h"
#include"file_center/loaders/shader.h"
#include"file_center/loaders/mesh.h"
#include"file_center/loaders/image.h"
#include"file_center/config.h"
#include"file_center/log.h"
#include"util/path.h"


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

/*
 *  Reload helpers take a resolved filesystem path (search-root join), not the
 *  bare caller key. fc_make_* opens the path as-is (no search-dir walk).
 *  Payload is swapped into the cached asset shell so pointer identity is kept.
 */
static b8 reload_config(const char* fs_path, Config* asset)
{
    if (asset == NULL || fs_path == NULL)
    {
        return false;
    }

    /* Fresh open so atomic editor saves (unlink+create) are visible. */
    Mint_File_Handle owned_source = asset->source;
    Mint_File_Handle source = file_open(fs_path, FILE_READ);
    if (!source.valid)
    {
        FILE_CENTER_ERROR("Hot reload config at %c failed (open)", fs_path);
        return false;
    }

    if (!config_reload(asset, source))
    {
        file_close(&source);
        FILE_CENTER_ERROR("Hot reload config at %c failed", fs_path);
        return false;
    }

    file_close(&source);
    asset->source = owned_source;
    return true;
}

static b8 reload_image(const char* fs_path, Image* asset)
{
    if (asset == NULL || fs_path == NULL)
    {
        return false;
    }

    String_View path = string_view_from_cstr(fs_path);
    Image* fresh = (Image*)fc_make_image(&path, NULL);
    if (fresh == NULL)
    {
        FILE_CENTER_ERROR("Hot reload image at %c failed", fs_path);
        return false;
    }

    u8* old_bytes = asset->bytes;
    *asset = *fresh;
    asset->dirty = true;
    fresh->bytes = old_bytes;
    fc_image_destroy(fresh);
    return true;
}

static b8 reload_mesh(const char* fs_path, Mesh* asset)
{
    if (asset == NULL || fs_path == NULL)
    {
        return false;
    }

    String_View path = string_view_from_cstr(fs_path);
    Mesh* fresh = (Mesh*)fc_make_mesh(&path, NULL);
    if (fresh == NULL)
    {
        FILE_CENTER_ERROR("Hot reload mesh at %c failed", fs_path);
        return false;
    }

    const f32* old_vertices = asset->vertices;
    const u32* old_indices = asset->vertex_indices;
    *asset = *fresh;
    asset->dirty = true;
    fresh->vertices = old_vertices;
    fresh->vertex_indices = old_indices;
    fc_mesh_destroy(fresh);
    return true;
}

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
        String_View key = path_from_cstr(info->path);
        Asset_Resolved resolved = asset_storage_resolve(storage, &key);
        if (resolved.resolved == NULL || resolved.resolved->chars == NULL)
        {
            continue;
        }

        File_Info new_info = file_info(resolved.resolved->chars);
        if (!new_info.exists || new_info.last_write <= info->last_write)
        {
            continue;
        }

        /*
         *  Mutate the asset keyed by the caller path (e.g. "log.json"), not a
         *  second entry under the resolved FS path. Open/reload via the resolved
         *  path so fc_make_* does not look for a bare name under CWD.
         */
        void* asset = resolved.asset;
        b8 ok = false;
        switch (type)
        {
            case ASSET_TYPE_CONFIG:
                if (asset == NULL)
                {
                    asset = fc_config_load(info->path);
                }
                ok = reload_config(resolved.resolved->chars, (Config*)asset);
                break;
            case ASSET_TYPE_IMAGE:
                if (asset == NULL)
                {
                    asset = image_load(info->path);
                }
                ok = reload_image(resolved.resolved->chars, (Image*)asset);
                break;
            case ASSET_TYPE_MESH:
                if (asset == NULL)
                {
                    asset = mesh_load(info->path);
                }
                ok = reload_mesh(resolved.resolved->chars, (Mesh*)asset);
                break;
            default:
                FILE_CENTER_ERROR("hotswap_check: invalid asset type");
                break;
        }

        /* Only advance stored mtime after a successful reload so failures retry. */
        if (ok)
        {
            hotswap_update_info_preserve_path(info, &new_info);
        }
    }
}

void hotswap_register(String_View* path, Asset_Type type)
{
    #ifndef DEBUG
        FILE_CENTER_WARNING("hotswap_register: hot reload is not enabled. To enable, compile with DEBUG flag, or define macro DEBUG.");
        return;
    #endif
    #ifdef DEBUG

    if (type < 0 || type >= ASSET_TYPE_COUNT)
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
}

void hotswap_check()
{
    #ifndef DEBUG
        FILE_CENTER_WARNING("hotswap_check: hot reload is not enabled. To enable, compile with DEBUG flag, or define macro DEBUG.");
        return;
    #endif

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
}
