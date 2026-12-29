#include "graphics/pipeline/shape/pipeline.h"
#include "core/memory_context.h"
#include "data_structures/buffer.h"
#include "data_structures/hashmap.h"
#include "graphics/cpu_storage/batch.h"
#include "graphics/pipeline/gpu_buffer.h"
#include "graphics/gpu/graphics_program.h"
#include "graphics/gpu/vao.h"
#include "graphics/mesh.h"
#include "graphics/log.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "graphics/pipeline/shape/instance.h"
#include "graphics/pipeline/shape/uniform.h"

#define SHAPE2D_INSTANCE_STRIDE (sizeof(i32) + (sizeof(Vec2) * 2) + (sizeof(Vec3) * 1) + (sizeof(f32) * 1))

void shape2D_pipeline_link_quad_mesh(VAO* vao, u64 instance_count)
{
    (void)(instance_count);
    vao_bind(vao);

    // Mesh linkage
    vao_link_attrib(vao, 0, 2, GL_FLOAT, sizeof(f32) * 2, (void*)0);
    vao_attrib_divisor(vao, 0, 0);
}

void shape2D_pipeline_link_instance_data(VAO* vao, u64 instance_count)
{
    vao_bind(vao);
    u64 stride = 0;

    // depth (integer attribute)
    vao_link_attrib_i(vao, 1, 1, GL_INT, SHAPE2D_INSTANCE_STRIDE, (void*)(stride + instance_count * SHAPE2D_INSTANCE_STRIDE));
    vao_attrib_divisor(vao, 1, 1);
    stride += sizeof(u32);

    // pos 
    vao_link_attrib(vao, 2, 2, GL_FLOAT, SHAPE2D_INSTANCE_STRIDE, (void*)(stride + instance_count * SHAPE2D_INSTANCE_STRIDE));
    vao_attrib_divisor(vao, 2, 1);
    stride += sizeof(Vec2);

    // size 
    vao_link_attrib(vao, 3, 2, GL_FLOAT, SHAPE2D_INSTANCE_STRIDE, (void*)(stride + instance_count * SHAPE2D_INSTANCE_STRIDE));
    vao_attrib_divisor(vao, 3, 1);
    stride += sizeof(Vec2);

    // color
    vao_link_attrib(vao, 4, 3, GL_FLOAT, SHAPE2D_INSTANCE_STRIDE, (void*)(stride + instance_count * SHAPE2D_INSTANCE_STRIDE));
    vao_attrib_divisor(vao, 4, 1);
    stride += sizeof(Vec3);

    // rotation
    vao_link_attrib(vao, 5, 1, GL_FLOAT, SHAPE2D_INSTANCE_STRIDE, (void*)(stride + instance_count * SHAPE2D_INSTANCE_STRIDE));
    vao_attrib_divisor(vao, 5, 1);
    stride += sizeof(f32);
}

Shape2D_Pipeline shape2D_pipeline_create(Mat3* projection, Shader* shader, Camera* camera)
{
    GRAPHICS_ASSERT(shader != NULL, "Cannot create shape2D_pipeline with NULL shader");

    Shape2D_Pipeline pipeline = (Shape2D_Pipeline){
        .spec = pipeline_spec_create(shape2D_serialize, shape2D_uniform_hash, shape2D_uniform_equals, sizeof(Shape2D_Uniform), alignof(Shape2D_Uniform)),
        .projection = projection,
        .program = graphics_program_create(memory_context.scratch_arena, shader),
        .camera = camera,
        .gpu_buffer = pipeline_gpu_buffer_create(shape2D_mesh, shape2D_uniform_set, shape2D_pipeline_link_quad_mesh, shape2D_pipeline_link_instance_data)
    };

    graphics_program_compile(&pipeline.program);
    return pipeline;
}

void shape2D_pipeline_destroy(Shape2D_Pipeline* pipeline)
{
    GRAPHICS_ASSERT(pipeline != NULL, "Cannot destroy a NULL Shape2D_Pipeline");

    pipeline_gpu_buffer_destroy(pipeline->gpu_buffer);
    graphics_program_destroy(&pipeline->program);
}

void shape2D_pipeline_hotswap(Shape2D_Pipeline* pipeline)
{
    GRAPHICS_ASSERT(pipeline != NULL, "Attempted to render a NULL Shape2D_Pipeline");

    Graphics_Program* program = &pipeline->program;
    if (program->shader->dirty)
    {
        GRAPHICS_INFO("Hot-reloading shader for pipeline %u", pipeline->spec.id);
        graphics_program_relink(program);
    }
    graphics_program_bind(program);
}

void shape2D_pipeline_render(Shape2D_Pipeline* pipeline, Mint_Graphics_CPU_Storage_Registry* registry)
{
    GRAPHICS_ASSERT(pipeline != NULL, "Attempted to render a NULL Shape2D_Pipeline");

    Graphics_Program* program = &pipeline->program;
    graphics_program_bind(program);
    graphics_program_set_uniform_mat3(program, "projection", *pipeline->projection);
    graphics_program_set_uniformf(program, "cam_zoom", pipeline->camera->zoom);
    graphics_program_set_uniform2f(program, "cam_pos", pipeline->camera->pos);

    Hashmap** batches = mint_graphics_cpu_storage_registry_get_batches(registry, pipeline->spec);
    u64 combined_size = 0;
    Draw_Data* draw_data;
    buffer_create(draw_data, memory_context.persistent_heap);
    for (u64 i = 0; i < buffer_length(batches); i++)
    {
        // get iterator, smash data down into draw_data
        Hashmap_Iterator it = hashmap_iterator(batches[i]);
        Key_Value pair = hashmap_next(&it);
        while (pair.value != NULL && pair.key != NULL)
        {
            Batch* cpu_b = (Batch*)(pair.value);
            Draw_Data batch_data = (Draw_Data){
                .uniform = pair.key,
                .instance_data = cpu_b->bytes,
                .instance_count = cpu_b->instance_count
            };
            buffer_push(draw_data, batch_data);
            combined_size += batch_data.instance_count * SHAPE2D_INSTANCE_STRIDE;
            pair = hashmap_next(&it);
        }
    }
    Frame_Draw_Data data = (Frame_Draw_Data){.draws=draw_data, .total_bytes=combined_size};
    pipeline_gpu_buffer_upload(pipeline->gpu_buffer, data, SHAPE2D_INSTANCE_STRIDE, &pipeline->program);

    buffer_destroy(draw_data);
    buffer_destroy(batches);
    graphics_program_unbind();
}
