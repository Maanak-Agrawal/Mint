#include"graphics/pipeline/line/pipeline.h"
#include "core/memory.h"
#include"graphics/log.h"
#include "data_structures/array.h"
#include"graphics/pipeline/internal/batch.h"
#include "core/memory_context.h"
#include "graphics/gpu/ebo.h"
#include "graphics/gpu/graphics_program.h"
#include"graphics/gpu/vao.h"
#include "graphics/mesh.h"
#include "graphics/pipeline/line/instance.h"
#include "graphics/pipeline/line/uniform.h"

#define LINE2D_INSTANCE_STRIDE (sizeof(i32) + (sizeof(Vec2) * 2) + (sizeof(Vec3) * 1) + (sizeof(f32) * 1))

static void pipeline_link_vao(Line_Pipeline* p)
{
    VAO* vao = &p->vao;
    VBO* vbo = &p->mesh_vbo;
    vao_bind(vao);
    vbo_bind(vbo);

    // Mesh linkage
    vao_link_attrib(vao, 0, 2, GL_FLOAT, sizeof(f32) * 2, (void*)0);
    vao_attrib_divisor(vao, 0, 0);

    // instance data linkage:
    vbo = &p->data_vbo;
    vbo_bind(vbo);

    // depth (integer attribute)
    vao_link_attrib_i(vao, 1, 1, GL_INT, LINE2D_INSTANCE_STRIDE, (void*)0);
    vao_attrib_divisor(vao, 1, 1);

    // start
    vao_link_attrib(vao, 2, 2, GL_FLOAT, LINE2D_INSTANCE_STRIDE, (void*)sizeof(i32));
    vao_attrib_divisor(vao, 2, 1);

    // end
    vao_link_attrib(vao, 3, 2, GL_FLOAT, LINE2D_INSTANCE_STRIDE, (void*)(sizeof(i32) + sizeof(Vec2)));
    vao_attrib_divisor(vao, 3, 1);

    // width
    vao_link_attrib(vao, 4, 1, GL_FLOAT, LINE2D_INSTANCE_STRIDE, (void*)(sizeof(i32) + (sizeof(Vec2) * 2)));
    vao_attrib_divisor(vao, 4, 1);

    // color
    vao_link_attrib(vao, 5, 3, GL_FLOAT, LINE2D_INSTANCE_STRIDE, (void*)(sizeof(i32) + (sizeof(Vec2) * 2) + (sizeof(f32))));
    vao_attrib_divisor(vao, 5, 1);

    vao_unbind();
    vbo_unbind();
}

Line_Pipeline line_pipeline_create(Mat3 projection, Shader* shader, Camera* camera, Mat3* projection)
{
    GRAPHICS_ASSERT(shader != NULL, "cannot create line pipeline with a NULL shader");

    Line_Pipeline pipeline = (Line_Pipeline){
        .spec = pipeline_spec_create(line_serialize, sizeof(Line_Uniform), alignof(Line_Uniform)),
        .projection = projection,
        .program = graphics_program_create(memory_context.scratch_arena, shader),
        .camera = camera,
        .mesh_vbo = vbo_create(
            (const u8*)(shape2D_mesh.vertices),
            (u32)(shape2D_mesh.vertex_count * 2 * sizeof(f32)),
            GL_STATIC_DRAW
        ),
        .data_vbo = vbo_create(NULL, 1, GL_DYNAMIC_DRAW),
        .mesh_ebo = ebo_create(
            shape2D_mesh.vertex_indices,
            (u32)(shape2D_mesh.index_count * sizeof(u32)),
            GL_STATIC_DRAW
        ),
        .vao = vao_create()
    };

    pipeline_link_vao(&pipeline);

    GRAPHICS_ASSERT(graphics_program_compile(&pipeline.program), "Line Pipeline shader compile/link Failed");
    return pipeline;
}

void line_pipeline_destroy(Line_Pipeline* pipeline)
{
    GRAPHICS_ASSERT(pipeline != NULL, "attempted to destroy a NULL line pipeline");

    vbo_destroy(&pipeline->mesh_vbo);
    ebo_destroy(&pipeline->mesh_ebo);
    vbo_destroy(&pipeline->data_vbo);
    vao_destroy(&pipeline->vao);
    graphics_program_destroy(&pipeline->program);
}

/*
    This whole function changes completely; I want to upgrade this a lot.
    Basically, we can combine N CPU buffers into 1 GPU write, and do this
    using essentially a cross hardware `memcpy`. Then we can issue
    N draw calls, and swap uniforms everytime.
    We increase the CPU over-head ever so slightly, but we decrease
    the number of CPU -> GPU writes drastically, so its very worth it.
*/
void line_pipeline_render(Line_Pipeline* pipeline)
{
    GRAPHICS_ASSERT(pipeline != NULL, "cannot render a NULL line pipeline");

    Graphics_Program* program = &pipeline->program;
    graphics_program_bind(program);
    if (program->shader->dirty)
    {
        GRAPHICS_INFO("Hot-reloading shader");
        GRAPHICS_ASSERT(graphics_program_relink(program), "Hot-reload shader compile failed");
    }

    graphics_program_set_uniform_mat3(program, "projection", *pipeline->projection);
    graphics_program_set_uniformf(program, "cam_zoom", pipeline->camera->zoom);
    graphics_program_set_uniform2f(program, "cam_pos", pipeline->camera->pos);
    for (u64 i = 0; i < pipeline->batch_list->length; i++)
    {
        Batch* batch = (Batch*)(array_get(pipeline->batch_list, i));
        if (batch == NULL || batch->instance_count == 0)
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
