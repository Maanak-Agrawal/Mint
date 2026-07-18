#include"file_center/file_center.h"
#include"file_center/log.h"
#include"core/memory.h"
#include"core/memory_context.h"
#include"allocators/freelist.h"
#include"allocators/generic_allocator.h"
#include"data_structures/array.h"
#include"data_structures/hashmap.h"
#include"data_structures/string.h"
#include"util/path.h"
#include"stb_image.h"
#include"fast_obj.h"
#include<string.h>

struct File_Center
{
    // Hashmaps are String_View* (interned) -> Resource* (reference mode)

    Hashmap resources;
    Array* all_resources;

    Hashmap configs;
    Array* all_configs;

    Hashmap images;
    Array* all_images;

    Hashmap shaders;
    Array* all_shaders;

    Hashmap meshes;
    Array* all_meshes;
};

static File_Center file_center;
File_Center* fc;

static void fc_image_destroy(Image* image)
{
    if (image == NULL)
    {
        return;
    }

    if (image->bytes != NULL)
    {
        stbi_image_free(image->bytes);
        image->bytes = NULL;
    }

    freelist_free(memory_context.persistent_heap, (b8*)image);
}

static void fc_shader_destroy(Shader* shader)
{
    if (shader == NULL)
    {
        return;
    }

    freelist_free(memory_context.persistent_heap, (b8*)shader);
}

static void fc_mesh_destroy(Mesh* mesh)
{
    if (mesh == NULL)
    {
        return;
    }

    if (mesh->vertices != NULL)
    {
        freelist_free(memory_context.persistent_heap, (b8*)(void*)mesh->vertices);
        mesh->vertices = NULL;
    }
    if (mesh->vertex_indices != NULL)
    {
        freelist_free(memory_context.persistent_heap, (b8*)(void*)mesh->vertex_indices);
        mesh->vertex_indices = NULL;
    }

    freelist_free(memory_context.persistent_heap, (b8*)mesh);
}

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
    return key;
}

static String_View* fc_shader_cache_key(const char* vertex_path, const char* fragment_path)
{
    String_View* vert_key = path_intern_key(path_from_cstr(vertex_path));
    String_View* frag_key = path_intern_key(path_from_cstr(fragment_path));
    if (vert_key == NULL || frag_key == NULL)
    {
        return NULL;
    }

    String combined = string_create(vert_key->chars);
    if (combined.chars == NULL)
    {
        return NULL;
    }
    string_concat(&combined, "|");
    string_concat(&combined, frag_key->chars);

    String_View* key = string_intern(combined.chars);
    string_destroy(&combined);
    return key;
}

void file_center_init()
{
    FILE_CENTER_INFO("Initializing File Center");
    mint_logger_register_channel(mint_log_default(), MINT_LOG_FILE_CENTER, MINT_LOG_INFO);

    file_center = (File_Center){
        .resources = hmap_create(String_View, void*, Hashmap_Referenced, hash_path, path_view_equals),
        .configs = hmap_create(String_View, void*, Hashmap_Referenced, hash_path, path_view_equals),
        .images = hmap_create(String_View, void*, Hashmap_Referenced, hash_path, path_view_equals),
        .shaders = hmap_create(String_View, void*, Hashmap_Referenced, hash_path, path_view_equals),
        .meshes = hmap_create(String_View, void*, Hashmap_Referenced, hash_path, path_view_equals),
        .all_resources = arr_create_reserve(void*, Array_Reference, 32),
        .all_configs = arr_create_reserve(void*, Array_Reference, 32),
        .all_images = arr_create_reserve(void*, Array_Reference, 32),
        .all_shaders = arr_create_reserve(void*, Array_Reference, 32),
        .all_meshes = arr_create_reserve(void*, Array_Reference, 32)
    };
    fc = &file_center;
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

    if (file_center.all_meshes != NULL)
    {
        for (u64 i = 0; i < file_center.all_meshes->length; i++)
        {
            Mesh* mesh = (Mesh*)array_get(file_center.all_meshes, i);
            if (mesh == NULL)
            {
                FILE_CENTER_WARNING("file_center_shutdown: NULL Mesh at index %u", i);
                continue;
            }
            fc_mesh_destroy(mesh);
        }
    }

    if (file_center.all_shaders != NULL)
    {
        for (u64 i = 0; i < file_center.all_shaders->length; i++)
        {
            Shader* shader = (Shader*)array_get(file_center.all_shaders, i);
            if (shader == NULL)
            {
                FILE_CENTER_WARNING("file_center_shutdown: NULL Shader at index %u", i);
                continue;
            }
            fc_shader_destroy(shader);
        }
    }

    if (file_center.all_images != NULL)
    {
        for (u64 i = 0; i < file_center.all_images->length; i++)
        {
            Image* image = (Image*)array_get(file_center.all_images, i);
            if (image == NULL)
            {
                FILE_CENTER_WARNING("file_center_shutdown: NULL Image at index %u", i);
                continue;
            }
            fc_image_destroy(image);
        }
    }

    if (file_center.all_configs != NULL)
    {
        for (u64 i = 0; i < file_center.all_configs->length; i++)
        {
            Config* config = (Config*)array_get(file_center.all_configs, i);
            if (config == NULL)
            {
                FILE_CENTER_WARNING("file_center_shutdown: NULL Config at index %u", i);
                continue;
            }
            config_destroy(config);
        }
    }

    if (file_center.all_resources != NULL)
    {
        for (u64 i = 0; i < file_center.all_resources->length; i++)
        {
            Mint_File_Handle* handle = (Mint_File_Handle*)array_get(file_center.all_resources, i);
            if (handle == NULL)
            {
                FILE_CENTER_WARNING("file_center_shutdown: NULL Mint_File_Handle at index %u", i);
                continue;
            }
            file_close(handle);
            freelist_free(memory_context.persistent_heap, (b8*)handle);
        }
    }

    array_destroy(file_center.all_meshes);
    array_destroy(file_center.all_shaders);
    array_destroy(file_center.all_images);
    array_destroy(file_center.all_configs);
    array_destroy(file_center.all_resources);

    hashmap_destroy(&file_center.meshes);
    hashmap_destroy(&file_center.shaders);
    hashmap_destroy(&file_center.images);
    hashmap_destroy(&file_center.configs);
    hashmap_destroy(&file_center.resources);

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

    Mint_File_Handle* existing = (Mint_File_Handle*)hashmap_get(&file_center.resources, key);
    if (existing != NULL)
    {
        return existing;
    }

    Mint_File_Handle opened = file_open(key->chars, mode);
    if (!opened.valid)
    {
        FILE_CENTER_ERROR("fc_file_load: failed to open '%c'", key->chars);
        return NULL;
    }

    Mint_File_Handle* handle = flallocate(
        memory_context.persistent_heap,
        Mint_File_Handle,
        MINT_ALLOCATION_NONE
    );
    if (handle == NULL)
    {
        FILE_CENTER_ERROR("fc_file_load: failed to allocate Mint_File_Handle");
        file_close(&opened);
        return NULL;
    }

    *handle = opened;
    hashmap_put(&file_center.resources, key, handle, NULL);
    array_push(file_center.all_resources, handle);

    FILE_CENTER_INFO("fc_file_load: loaded '%c'", key->chars);
    return handle;
}

Config* fc_config_load(const char* path)
{
    String_View* key = fc_path_key("fc_config_load", path);
    if (key == NULL)
    {
        return NULL;
    }

    Config* existing = (Config*)hashmap_get(&file_center.configs, key);
    if (existing != NULL)
    {
        return existing;
    }

    Mint_File_Handle* source = fc_file_load(path, FILE_READ_WRITE);
    if (source == NULL)
    {
        FILE_CENTER_ERROR("fc_config_load: failed to open source for '%c'", key->chars);
        return NULL;
    }

    Config_Code code;
    Generic_Allocator heap = memory_context.persistent_heap_generic;
    Config* config = config_load(*source, &heap, &code);
    if (config == NULL)
    {
        FILE_CENTER_ERROR(
            "fc_config_load: failed to load config '%c' (code %i)",
            key->chars,
            (i64)code
        );
        return NULL;
    }

    hashmap_put(&file_center.configs, key, config, NULL);
    array_push(file_center.all_configs, config);

    FILE_CENTER_INFO("fc_config_load: loaded '%c'", key->chars);
    return config;
}

Image* image_load(const char* path)
{
    String_View* key = fc_path_key("image_load", path);
    if (key == NULL)
    {
        return NULL;
    }

    Image* existing = (Image*)hashmap_get(&file_center.images, key);
    if (existing != NULL)
    {
        return existing;
    }

    Mint_File_Handle* source = fc_file_load(path, FILE_READ);
    if (source == NULL)
    {
        FILE_CENTER_ERROR("image_load: failed to open source for '%c'", key->chars);
        return NULL;
    }

    u64 size = file_size(*source);
    if (!file_seek(*source, 0, FILE_SEEK_BEGIN))
    {
        FILE_CENTER_ERROR("image_load: failed to seek '%c' to begin", key->chars);
        return NULL;
    }

    Generic_Allocator heap = memory_context.persistent_heap_generic;
    u8* buf = allocate_n(&heap, u8, size, MINT_ALLOCATION_NONE);
    if (buf == NULL)
    {
        FILE_CENTER_ERROR("image_load: failed to allocate read buffer (%u bytes)", size);
        return NULL;
    }

    u64 read = file_read(*source, buf, size);
    if (read != size)
    {
        generic_free(&heap, buf);
        FILE_CENTER_ERROR("image_load: short read (%u / %u)", read, size);
        return NULL;
    }

    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_uc* pixels = stbi_load_from_memory(buf, (int)size, &width, &height, &channels, 0);
    generic_free(&heap, buf);

    if (pixels == NULL)
    {
        const char* reason = stbi_failure_reason();
        FILE_CENTER_ERROR(
            "image_load: decode failed: %c",
            reason != NULL ? reason : "unknown"
        );
        return NULL;
    }

    Image_Channels format;
    if (channels == 3)
    {
        format = IMAGE_FORMAT_RGB;
    }
    else if (channels == 4)
    {
        format = IMAGE_FORMAT_RGBA8;
    }
    else
    {
        stbi_image_free(pixels);
        FILE_CENTER_ERROR("image_load: unsupported channel count %i (need 3 or 4)", (i64)channels);
        return NULL;
    }

    Image* image = flallocate(memory_context.persistent_heap, Image, MINT_ALLOCATION_ZERO);
    if (image == NULL)
    {
        stbi_image_free(pixels);
        FILE_CENTER_ERROR("image_load: failed to allocate Image");
        return NULL;
    }

    image->source = *source;
    image->dirty = false;
    image->width = (u32)width;
    image->height = (u32)height;
    image->channels = format;
    image->bytes = pixels;

    hashmap_put(&file_center.images, key, image, NULL);
    array_push(file_center.all_images, image);

    FILE_CENTER_INFO("image_load: loaded '%c'", key->chars);
    return image;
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

    Shader* existing = (Shader*)hashmap_get(&file_center.shaders, key);
    if (existing != NULL)
    {
        return existing;
    }

    Mint_File_Handle* vertex = fc_file_load(vertex_path, FILE_READ);
    if (vertex == NULL)
    {
        FILE_CENTER_ERROR("shader_load: failed to open vertex shader '%c'", vertex_path);
        return NULL;
    }

    Mint_File_Handle* fragment = fc_file_load(fragment_path, FILE_READ);
    if (fragment == NULL)
    {
        FILE_CENTER_ERROR("shader_load: failed to open fragment shader '%c'", fragment_path);
        return NULL;
    }

    Shader* shader = flallocate(memory_context.persistent_heap, Shader, MINT_ALLOCATION_ZERO);
    if (shader == NULL)
    {
        FILE_CENTER_ERROR("shader_load: failed to allocate Shader");
        return NULL;
    }

    shader->dirty = false;
    shader->vertex = *vertex;
    shader->fragment = *fragment;

    hashmap_put(&file_center.shaders, key, shader, NULL);
    array_push(file_center.all_shaders, shader);

    FILE_CENTER_INFO("shader_load: loaded '%c' | '%c'", vertex_path, fragment_path);
    return shader;
}

/*
 *  See file_center.h for API docs, fast_obj indexing notes, and FILE_CENTER_ERROR catalog.
 */
Mesh* mesh_load(const char* path)
{
    String_View* key = fc_path_key("mesh_load", path);
    if (key == NULL)
    {
        return NULL;
    }

    Mesh* existing = (Mesh*)hashmap_get(&file_center.meshes, key);
    if (existing != NULL)
    {
        return existing;
    }

    Mint_File_Handle* source = fc_file_load(path, FILE_READ);
    if (source == NULL)
    {
        FILE_CENTER_ERROR("mesh_load: failed to open source for '%c'", key->chars);
        return NULL;
    }

    fastObjMesh* obj = fast_obj_read(key->chars);
    if (obj == NULL)
    {
        FILE_CENTER_ERROR(
            "mesh_load: could not parse OBJ file '%c' (missing, unreadable, or invalid)",
            key->chars
        );
        return NULL;
    }

    /*
     *  fast_obj always inserts a dummy position at index 0, so position_count
     *  is 1 when the file has no real "v" vertices. We need at least one real vertex.
     */
    if (obj->position_count <= 1)
    {
        FILE_CENTER_ERROR(
            "mesh_load: OBJ '%c' has no vertex positions (no usable 'v' lines)",
            key->chars
        );
        fast_obj_destroy(obj);
        return NULL;
    }

    u32 vertex_count = obj->position_count - 1;
    u32 index_count = 0;
    for (u32 f = 0; f < obj->face_count; f++)
    {
        u32 n = obj->face_vertices[f];
        if (n >= 3)
        {
            index_count += (n - 2) * 3;
        }
    }

    if (index_count == 0)
    {
        FILE_CENTER_ERROR(
            "mesh_load: OBJ '%c' has no faces with 3+ vertices (nothing to draw)",
            key->chars
        );
        fast_obj_destroy(obj);
        return NULL;
    }

    f32* vertices = flallocate_n(memory_context.persistent_heap, f32, vertex_count * 3, MINT_ALLOCATION_NONE);
    if (vertices == NULL)
    {
        FILE_CENTER_ERROR(
            "mesh_load: out of memory allocating %u vertex floats for '%c'",
            vertex_count * 3,
            key->chars
        );
        fast_obj_destroy(obj);
        return NULL;
    }
    memcpy(vertices, obj->positions + 3, (size_t)vertex_count * 3 * sizeof(f32));

    u32* indices = flallocate_n(memory_context.persistent_heap, u32, index_count, MINT_ALLOCATION_NONE);
    if (indices == NULL)
    {
        FILE_CENTER_ERROR(
            "mesh_load: out of memory allocating %u indices for '%c'",
            index_count,
            key->chars
        );
        freelist_free(memory_context.persistent_heap, (b8*)vertices);
        fast_obj_destroy(obj);
        return NULL;
    }

    u32 out = 0;
    u32 index_offset = 0;
    for (u32 f = 0; f < obj->face_count; f++)
    {
        u32 n = obj->face_vertices[f];
        if (n < 3)
        {
            index_offset += n;
            continue;
        }

        for (u32 t = 0; t < n - 2; t++)
        {
            fastObjUInt i0 = obj->indices[index_offset].p;
            fastObjUInt i1 = obj->indices[index_offset + t + 1].p;
            fastObjUInt i2 = obj->indices[index_offset + t + 2].p;

            if (i0 == 0 || i1 == 0 || i2 == 0
                || i0 > vertex_count || i1 > vertex_count || i2 > vertex_count)
            {
                FILE_CENTER_ERROR(
                    "mesh_load: OBJ '%c' face %u references a missing/out-of-range vertex (face 'f' line is broken)",
                    key->chars,
                    f
                );
                freelist_free(memory_context.persistent_heap, (b8*)indices);
                freelist_free(memory_context.persistent_heap, (b8*)vertices);
                fast_obj_destroy(obj);
                return NULL;
            }

            indices[out++] = (u32)(i0 - 1);
            indices[out++] = (u32)(i1 - 1);
            indices[out++] = (u32)(i2 - 1);
        }
        index_offset += n;
    }

    fast_obj_destroy(obj);

    Mesh* mesh = flallocate(memory_context.persistent_heap, Mesh, MINT_ALLOCATION_ZERO);
    if (mesh == NULL)
    {
        FILE_CENTER_ERROR("mesh_load: out of memory allocating Mesh for '%c'", key->chars);
        freelist_free(memory_context.persistent_heap, (b8*)indices);
        freelist_free(memory_context.persistent_heap, (b8*)vertices);
        return NULL;
    }

    mesh->source = *source;
    mesh->dirty = false;
    mesh->vertices = vertices;
    mesh->vertex_indices = indices;
    mesh->vertex_count = vertex_count;
    mesh->index_count = index_count;

    hashmap_put(&file_center.meshes, key, mesh, NULL);
    array_push(file_center.all_meshes, mesh);

    FILE_CENTER_INFO(
        "mesh_load: loaded '%c' (%u verts, %u indices)",
        key->chars,
        vertex_count,
        index_count
    );
    return mesh;
}
