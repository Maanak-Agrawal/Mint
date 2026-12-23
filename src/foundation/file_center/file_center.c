#include"file_center/file_center.h"
#include"file_center/internal/file_center_priv.h"
#include"file_center/log.h"
#include"file_center/loaders/file.h"
#include"file_center/loaders/config.h"
#include"file_center/loaders/image.h"
#include"file_center/loaders/shader.h"
#include"file_center/loaders/mesh.h"
#include "graphics/shader.h"
#include "platform/file.h"
#include<string.h>

File_Center file_center = (File_Center){0};
b8 initialized;

void file_center_init(const char* config_path)
{
    if (initialized)
    {
        FILE_CENTER_WARNING("File Center already initialized. Call shutdown first.");
        return;
    }
    FILE_CENTER_INFO("Initializing File Center");

    file_center = (File_Center){
        .resources = asset_storage_create_mac(32, "File", Mint_File_Handle, NULL, fc_file_destroy),
    };

    Mint_File_Handle* boot_file = fc_file_load(config_path, FILE_READ);
    FILE_CENTER_ASSERT(boot_file != NULL, "file_center_init: failed to open file center config '%c'", config_path);
    Config_Code code = (Config_Code){0};
    Config* config = config_load(*boot_file, &memory_context.persistent_heap_generic, &code);

    FILE_CENTER_ASSERT(config != NULL && code == CONFIG_OK, "file_center_init: failed to load config from '%c'", config_path);
    Array* config_paths = fc_own_search_dirs(config_get_string_array(config, "config_paths"));
    Array* image_paths = fc_own_search_dirs(config_get_string_array(config, "image_paths"));
    Array* mesh_paths = fc_own_search_dirs(config_get_string_array(config, "mesh_paths"));
    Array* shader_paths = fc_own_search_dirs(config_get_string_array(config, "shader_paths"));

    // NULL search dirs → loaders expect CWD-relative / absolute paths as given.
    file_center.configs = asset_storage_create_mac(32, "Config", Config, config_paths, fc_config_destroy);
    file_center.images = asset_storage_create_mac(32, "Image", Image, image_paths, fc_image_destroy);
    file_center.shaders = asset_storage_create_mac(32, "Shader", Shader, shader_paths, fc_shader_destroy);
    file_center.meshes = asset_storage_create_mac(32, "Mesh", Mesh, mesh_paths, fc_mesh_destroy);

    config_destroy(config, false, false);
    fc_config_load(config_path);
    initialized = true;
    FILE_CENTER_INFO("Finished Initialization of File Center");
}

void file_center_shutdown()
{
    if (!initialized)
    {
        FILE_CENTER_WARNING("File center never initialized. Please initialize before shutting down.");
        return;
    }
    FILE_CENTER_INFO("Shutting down File Center");

    asset_storage_destroy(&file_center.meshes);
    asset_storage_destroy(&file_center.shaders);
    asset_storage_destroy(&file_center.images);
    asset_storage_destroy(&file_center.configs);
    asset_storage_destroy(&file_center.resources);

    #ifdef MINT_ENABLE_HOT_RELOAD
    for (u64 i = 0; i < ASSET_TYPE_COUNT; i++)
    {
        if (file_center.swappable_files_info[i] != NULL)
        {
            array_destroy(file_center.swappable_files_info[i]);
        }
    }
    #endif

    file_center = (File_Center){0};
    initialized = false;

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
        FILE_CENTER_ASSERT(existing->mode == mode, "fc_file_load: '%c' already open with different mode", key->chars);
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
    // called here because validation is private to fc. fc_shader_cache_key doesn't have access to it.
    fc_validate_path("shader_load", vertex_path, "vertex_path");
    fc_validate_path("shader_load", fragment_path, "fragment_path");

    String_View* key = fc_shader_cache_key(vertex_path, fragment_path);
    FILE_CENTER_ASSERT(key != NULL, "shader_load: failed to build cahce key (key=%p)", key);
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

