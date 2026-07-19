#include"file_center/loaders/mesh.h"
#include"file_center/file_center.h"
#include"file_center/log.h"
#include"core/memory.h"
#include"core/memory_context.h"
#include"allocators/freelist.h"
#include"graphics/mesh.h"
#include"fast_obj.h"
#include<string.h>

void* fc_make_mesh(String_View* key, void* user)
{
    (void)user;

    Mint_File_Handle* source = fc_file_load(key->chars, FILE_READ);
    if (source == NULL)
    {
        FILE_CENTER_ERROR("mesh_load: failed to open source for '%c'", key->chars);
        return NULL;
    }

    fastObjMesh* obj = fast_obj_read(key->chars);
    if (obj == NULL)
    {
        FILE_CENTER_ERROR("mesh_load: could not parse OBJ file '%c' (missing, unreadable, or invalid)", key->chars);
        return NULL;
    }

    if (obj->position_count <= 1)
    {
        FILE_CENTER_ERROR("mesh_load: OBJ '%c' has no vertex positions (no usable 'v' lines)", key->chars);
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
        FILE_CENTER_ERROR("mesh_load: OBJ '%c' has no faces with 3+ vertices (nothing to draw)", key->chars);
        fast_obj_destroy(obj);
        return NULL;
    }

    f32* vertices = flallocate_n(memory_context.persistent_heap, f32, vertex_count * 3, MINT_ALLOCATION_NONE);
    if (vertices == NULL)
    {
        FILE_CENTER_ERROR("mesh_load: out of memory allocating %u vertex floats for '%c'", vertex_count * 3, key->chars);
        fast_obj_destroy(obj);
        return NULL;
    }
    memcpy(vertices, obj->positions + 3, (size_t)vertex_count * 3 * sizeof(f32));

    u32* indices = flallocate_n(memory_context.persistent_heap, u32, index_count, MINT_ALLOCATION_NONE);
    if (indices == NULL)
    {
        FILE_CENTER_ERROR("mesh_load: out of memory allocating %u indices for '%c'", index_count, key->chars);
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
                FILE_CENTER_ERROR("mesh_load: OBJ '%c' face %u references a missing/out-of-range vertex (face 'f' line is broken)", key->chars, f);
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
    FILE_CENTER_TRACE(
        "fc_make_mesh: '%c' verts=%u indices=%u",
        key->chars, (u64)vertex_count, (u64)index_count
    );
    return mesh;
}

void fc_mesh_destroy(void* ptr)
{
    Mesh* mesh = (Mesh*)ptr;
    if (mesh == NULL)
    {
        return;
    }

    FILE_CENTER_TRACE(
        "fc_mesh_destroy: mesh=%p verts=%u indices=%u",
        mesh, (u64)mesh->vertex_count, (u64)mesh->index_count
    );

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
