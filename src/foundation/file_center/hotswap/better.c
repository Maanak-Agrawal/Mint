#include"file_center/hotswap/hotswap.h"
#include"file_center/file_center.h"
#include"file_center/asset_storage.h"
#include"file_center/log.h"


#ifdef DEFINE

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


// Internal helper used in hotswap_check to check if a shader has been modified (since they have specialties)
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




