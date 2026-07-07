#include"graphics/pipeline/rectangle/pipeline.h"
#include"graphics/mesh.h"
#include<glad/glad.h>
#include<string.h>
#include"core/logger.h"

#define RECTANGLE_INSTANCE_STRIDE (sizeof(i32) + (sizeof(Vec2) * 2) + (sizeof(f32) * 3))

static void rectangle_batch_link(VAO* vao, VBO* vbo)
{
    vao_bind(vao);
    vbo_bind(vbo);

    vao_link_attrib(vao, 1, 1, GL_INT, RECTANGLE_INSTANCE_STRIDE, (void*)0);
    vao_attrib_divisor(vao, 1, 1);

    vao_link_attrib(vao, 2, 2, GL_FLOAT, RECTANGLE_INSTANCE_STRIDE, (void*)sizeof(i32));
    vao_attrib_divisor(vao, 2, 1);

    vao_link_attrib(vao, 3, 2, GL_FLOAT, RECTANGLE_INSTANCE_STRIDE, (void*)(sizeof(i32) + sizeof(Vec2)));
    vao_attrib_divisor(vao, 3, 1);

    vao_link_attrib(vao, 4, 3, GL_FLOAT, RECTANGLE_INSTANCE_STRIDE, (void*)(sizeof(i32) + (sizeof(Vec2) * 2)));
    vao_attrib_divisor(vao, 4, 1);

    vao_unbind();
    vbo_unbind(vbo);
}

static void rectangle_pipeline_link_quad(Rectangle_Pipeline* pipeline, VAO* vao)
{
    vao_bind(vao);
    vbo_bind(&pipeline->quad_vbo);
    vao_link_attrib(vao, 0, 2, GL_FLOAT, sizeof(f32) * 2, (void*)0);
    vao_attrib_divisor(vao, 0, 0);
    vao_unbind();
    vbo_unbind(&pipeline->quad_vbo);
}

Rectangle_Pipeline* rectangle_pipeline_create(Mat3 projection, Mint_File_Handle* vertex_shader, Mint_File_Handle* fragment_shader, Freelist* heap)
{
    if (heap == NULL || vertex_shader == NULL || fragment_shader == NULL)
    {
        return NULL;
    }

    Rectangle_Pipeline* pipeline = flallocate(heap, Rectangle_Pipeline, MINT_ALLOCATION_ZERO);
    if (pipeline == NULL)
    {
        return NULL;
    }

    pipeline->heap = heap;
    pipeline->projection = projection;
    pipeline->program = graphics_program_create(memory_context.scratch_arena, vertex_shader, fragment_shader);
    GRAPHICS_LOG("Vertex shader path: src/graphics/pipeline/rectangle/rectangle.vert");
    GRAPHICS_LOG("Fragment shader path: src/graphics/pipeline/rectangle/rectangle.frag");
    graphics_program_compile(&pipeline->program);

    pipeline->quad_vbo = vbo_create(
        (const u8*)rectangle_mesh,
        sizeof(rectangle_mesh),
        GL_STATIC_DRAW
    );

    pipeline->batches = hmap_create_heap(
        Rectangle_Uniform,
        Batch,
        Hashmap_Owned,
        heap,
        rectangle_uniform_hash,
        rectangle_uniform_equals
    );

    pipeline->batch_list = arr_create_custom(heap, Batch*, Array_Reference, 8);

    return pipeline;
}

void rectangle_pipeline_destroy(Rectangle_Pipeline* pipeline)
{
    if (pipeline == NULL)
    {
        return;
    }

    for (u64 i = 0; i < pipeline->batch_list->length; i++)
    {
        Batch* batch = (Batch*)array_get(pipeline->batch_list, i);
        if (batch == NULL)
        {
            continue;
        }

        if (batch->uniform != NULL)
        {
            freelist_free(pipeline->heap, (b8*)batch->uniform);
        }
        batch_destroy(batch);
    }

    array_destroy(pipeline->batch_list);
    hashmap_destroy(&pipeline->batches);
    vbo_destroy(&pipeline->quad_vbo);
    graphics_program_destroy(&pipeline->program);
    freelist_free(pipeline->heap, (b8*)pipeline);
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

        rectangle_pipeline_link_quad(pipeline, &new_batch.vao);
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

    graphics_program_bind(&pipeline->program);
    graphics_program_set_uniform_mat3(&pipeline->program, "projection", pipeline->projection);

    for (u64 i = 0; i < pipeline->batch_list->length; i++)
    {
        Batch* batch = (Batch*)(array_get(pipeline->batch_list, i));
        if (batch== NULL || batch->instance_count == 0)
        {
            continue;
        }

        batch_upload(batch, &pipeline->program);
        GRAPHICS_LOG(
            "DrawArraysInstanced\n\tProgram: %u\n\tVAO: %u\n\tVBO: %u\n\tVertices: %u\n\tInstances: %u",
            (u64)pipeline->program.id,
            (u64)batch->vao.id,
            (u64)batch->vbo.id,
            (u64)rectangle_vertex_count,
            batch->instance_count
        );
        glDrawArraysInstanced(GL_TRIANGLES, 0, rectangle_vertex_count, (GLsizei)batch->instance_count);
        batch_reset(batch);
    }

    graphics_program_unbind();
}
