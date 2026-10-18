#include"graphics/pipeline/line/pipeline.h"
#include"graphics/log.h"
#include "data_structures/array.h"
#include"graphics/pipeline/gpu_buffer.h"
#include "graphics/gpu/ebo.h"
#include "graphics/gpu/graphics_program.h"
#include"graphics/gpu/vao.h"
#include "graphics/mesh.h"
#include "graphics/pipeline/line/instance.h"
#include "graphics/pipeline/line/uniform.h"

#define LINE2D_INSTANCE_STRIDE (sizeof(i32) + (sizeof(Vec2) * 2) + (sizeof(Vec3) * 1) + (sizeof(f32) * 1))

void line_pipeline_link_quad_mesh(VAO* vao, u64 instance_count)
{
    (void)(instance_count);
    vao_bind(vao);

    vao_link_attrib(vao, 0, 2, GL_FLOAT, sizeof(f32) * 2, (void*)0);
    vao_attrib_divisor(vao, 0, 0);
}

void line_pipeline_link_instance_data(VAO* vao, u64 instance_count)
{
    u64 stride = 0;
    // depth (integer attribute)
    vao_link_attrib_i(vao, 1, 1, GL_INT, LINE2D_INSTANCE_STRIDE, (void*)((stride) + instance_count * LINE2D_INSTANCE_STRIDE));
    vao_attrib_divisor(vao, 1, 1);
    stride += sizeof(u32);

    // start
    vao_link_attrib(vao, 2, 2, GL_FLOAT, LINE2D_INSTANCE_STRIDE, (void*)((stride) + instance_count * LINE2D_INSTANCE_STRIDE));
    vao_attrib_divisor(vao, 2, 1);
    stride += sizeof(Vec2);

    // end
    vao_link_attrib(vao, 3, 2, GL_FLOAT, LINE2D_INSTANCE_STRIDE, (void*)((stride) + instance_count * LINE2D_INSTANCE_STRIDE));
    vao_attrib_divisor(vao, 3, 1);
    stride += sizeof(Vec2);

    // width
    vao_link_attrib(vao, 4, 1, GL_FLOAT, LINE2D_INSTANCE_STRIDE, (void*)(stride + instance_count * LINE2D_INSTANCE_STRIDE));
    vao_attrib_divisor(vao, 4, 1);
    stride += sizeof(f32);

    // color
    vao_link_attrib(vao, 5, 3, GL_FLOAT, LINE2D_INSTANCE_STRIDE, (void*)(stride + instance_count * LINE2D_INSTANCE_STRIDE));
    vao_attrib_divisor(vao, 5, 1);
    stride += sizeof(Vec3);

    vao_unbind();
}

Line_Pipeline line_pipeline_create(Mat3* projection, Shader* shader, Camera* camera)
{
    GRAPHICS_ASSERT(shader != NULL, "cannot create line pipeline with a NULL shader");

    Line_Pipeline pipeline = (Line_Pipeline){
        .spec = pipeline_spec_create(line_serialize, sizeof(Line_Uniform), alignof(Line_Uniform)),
        .projection = projection,
        .program = graphics_program_create(memory_context.scratch_arena, shader),
        .camera = camera,
        .gpu_buffer = pipeline_gpu_buffer_create(shape2D_mesh, line_uniform_set, line_pipeline_link_quad_mesh, line_pipeline_link_instance_data),
    };

    GRAPHICS_ASSERT(graphics_program_compile(&pipeline.program), "Line Pipeline shader compile/link Failed");
    return pipeline;
}

void line_pipeline_destroy(Line_Pipeline* pipeline)
{
    GRAPHICS_ASSERT(pipeline != NULL, "attempted to destroy a NULL line pipeline");

    pipeline_gpu_buffer_destroy(pipeline->gpu_buffer);
    graphics_program_destroy(&pipeline->program);
}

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
    // dig into the registry, get the hashmap that has our batches in it.
    //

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
