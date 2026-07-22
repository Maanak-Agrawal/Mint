#include"graphics/pipeline/rectangle/pipeline.h"
#include "core/logger.h"
#include"graphics/gpu/vao.h"
#include"graphics/gpu/ebo.h"
#include"graphics/pipeline/internal/batch.h"
#include"graphics/gpu/graphics_program.h"
#include"graphics/mesh.h"
#include"core/memory_context.h"
#include<glad/glad.h>
#include"graphics/log.h"

#define RECTANGLE_INSTANCE_STRIDE (sizeof(i32) + (sizeof(Vec2) * 2) + (sizeof(f32) * 4))

static void rectangle_batch_link(VAO* vao, VBO* vbo)
{
    vao_bind(vao);
    vbo_bind(vbo);

    // depth (integer attribute)
    vao_link_attrib_i(vao, 1, 1, GL_INT, RECTANGLE_INSTANCE_STRIDE, (void*)0);
    vao_attrib_divisor(vao, 1, 1);

    // pos 
    vao_link_attrib(vao, 2, 2, GL_FLOAT, RECTANGLE_INSTANCE_STRIDE, (void*)sizeof(i32));
    vao_attrib_divisor(vao, 2, 1);

    // size 
    vao_link_attrib(vao, 3, 2, GL_FLOAT, RECTANGLE_INSTANCE_STRIDE, (void*)(sizeof(i32) + sizeof(Vec2)));
    vao_attrib_divisor(vao, 3, 1);

    // color
    vao_link_attrib(vao, 4, 3, GL_FLOAT, RECTANGLE_INSTANCE_STRIDE, (void*)(sizeof(i32) + (sizeof(Vec2) * 2)));
    vao_attrib_divisor(vao, 4, 1);

    // rotation
    vao_link_attrib(vao, 5, 1, GL_FLOAT, RECTANGLE_INSTANCE_STRIDE, (void*)(sizeof(i32) + (sizeof(Vec2) * 2) + (sizeof(f32) * 3)));
    vao_attrib_divisor(vao, 5, 1);

    vao_unbind();
    vbo_unbind(vbo);
}

static void rectangle_pipeline_link_mesh(Rectangle_Pipeline* pipeline, VAO* vao)
{
    vao_bind(vao);
    vbo_bind(&pipeline->mesh_vbo);
    // mesh
    vao_link_attrib(vao, 0, 2, GL_FLOAT, sizeof(f32) * 2, (void*)0);
    vao_attrib_divisor(vao, 0, 0);
    vao_unbind();
    vbo_unbind(&pipeline->mesh_vbo);
}

Rectangle_Pipeline rectangle_pipeline_create(Mat3 projection, Shader* shader, Freelist* heap)
{
    if (heap == NULL || shader == NULL)
    {
        return (Rectangle_Pipeline){0};
    }

    Rectangle_Pipeline pipeline = (Rectangle_Pipeline){
        .heap = heap,
        .projection = projection,
        .cam_zoom = 1.0f,
        .cam_pos = (Vec2){0.0f, 0.0f},
        .program = graphics_program_create(memory_context.scratch_arena, shader),
        .mesh_vbo = vbo_create(
            (const u8*)rectangle_mesh.vertices,
            (u32)(rectangle_mesh.vertex_count * 2 * sizeof(f32)),
            GL_STATIC_DRAW
        ),
        .mesh_ebo = ebo_create(
            rectangle_mesh.vertex_indices,
            (u32)(rectangle_mesh.index_count * sizeof(u32)),
            GL_STATIC_DRAW
        ),
        .batches = hmap_create_heap(
            Rectangle_Uniform,
            Batch,
            Hashmap_Owned,
            heap,
            rectangle_uniform_hash,
            rectangle_uniform_equals
        ),
        .batch_list = arr_create_custom(heap, Batch*, Array_Reference, 8)
    };
    GRAPHICS_TRACE("Vertex shader path: rectangle/rectangle.vert");
    GRAPHICS_TRACE("Fragment shader path: rectangle/rectangle.frag");
    if (!graphics_program_compile(&pipeline.program))
    {
        GRAPHICS_ERROR("Rectangle pipeline shader compile/link failed");
        rectangle_pipeline_destroy(&pipeline);
        return (Rectangle_Pipeline){0};
    }

    return pipeline;
}

void rectangle_pipeline_destroy(Rectangle_Pipeline* pipeline)
{
    if (pipeline == NULL)
    {
        return;
    }

    if (pipeline->batch_list != NULL)
    {
        for (u64 i = 0; i < pipeline->batch_list->length; i++)
        {
            Batch* batch = (Batch*)array_get(pipeline->batch_list, i);
            if (batch == NULL)
            {
                continue;
            }

            if (batch->uniform != NULL && pipeline->heap != NULL)
            {
                freelist_free(pipeline->heap, (b8*)batch->uniform);
            }
            batch_destroy(batch);
        }

        array_destroy(pipeline->batch_list);
        pipeline->batch_list = NULL;
    }

    hashmap_destroy(&pipeline->batches);
    vbo_destroy(&pipeline->mesh_vbo);
    ebo_destroy(&pipeline->mesh_ebo);
    graphics_program_destroy(&pipeline->program);
}

void rectangle_pipeline_add(Rectangle_Pipeline* pipeline, Rectangle instance, Rectangle_Uniform uniform)
{
    if (pipeline == NULL)
    {
        return;
    }

    Batch* batch = (Batch*)hashmap_get(&pipeline->batches, &uniform);
    if (batch == NULL)
    {
        Rectangle_Uniform* uniform_storage = flallocate(pipeline->heap, Rectangle_Uniform, MINT_ALLOCATION_NONE);
        if (uniform_storage == NULL)
        {
            return;
        }
        *uniform_storage = uniform;

        Batch new_batch = batch_create(
            pipeline->heap,
            uniform_storage,
            rectangle_serialize,
            rectangle_uniform_set,
            rectangle_batch_link
        );

        rectangle_pipeline_link_mesh(pipeline, &new_batch.vao);
        vao_bind(&new_batch.vao);
        ebo_bind(&pipeline->mesh_ebo);
        vao_unbind();
        hashmap_put(&pipeline->batches, uniform_storage, &new_batch, NULL);
        batch = (Batch*)hashmap_get(&pipeline->batches, uniform_storage);

        array_push(pipeline->batch_list, batch);
    }

    batch_add(batch, &instance);
}

void rectangle_pipeline_render(Rectangle_Pipeline* pipeline)
{
    if (pipeline == NULL)
    {
        return;
    }

    Graphics_Program* program = &pipeline->program;
    graphics_program_bind(program);
    if (program->shader->dirty)
    {
        GRAPHICS_INFO("Hot-reloading shader");
        if (!graphics_program_relink(program))
        {
            GRAPHICS_ERROR("Hot-reload shader compile failed");
            graphics_program_unbind();
            return;
        }
    }

    graphics_program_set_uniform_mat3(program, "projection", pipeline->projection);
    graphics_program_set_uniformf(program, "cam_zoom", pipeline->cam_zoom);
    graphics_program_set_uniform2f(program, "cam_pos", pipeline->cam_pos);

    for (u64 i = 0; i < pipeline->batch_list->length; i++)
    {
        Batch* batch = (Batch*)(array_get(pipeline->batch_list, i));
        if (batch== NULL || batch->instance_count == 0)
        {
            continue;
        }

        batch_upload(batch, &pipeline->program);
        ebo_bind(&pipeline->mesh_ebo);
        GRAPHICS_TRACE(
            "Draw Call VAO: %u VBO: %u EBO: %u Mesh vertex count: %u Instance Count: %u",
            batch->vao.id,
            batch->vbo.id,
            pipeline->mesh_ebo.id,
            pipeline->mesh_ebo.count,
            batch->instance_count
        );
        glDrawElementsInstanced(GL_TRIANGLES, pipeline->mesh_ebo.count, GL_UNSIGNED_INT, NULL, batch->instance_count);
        batch_reset(batch);
    }

    graphics_program_unbind();
}
