/*
    This abstraction is useless now. Im keeping it here while i finish up the re-wrtie
    so I have something I can look at while I refactor.
    Deleting once refactor is done.
*/


#include"graphics/pipeline/internal/gpu_batch.h"
#include"graphics/cpu_storage/cpu_batch.h"
#include<glad/glad.h>
#include"graphics/log.h"

GPU_Batch gpu_batch_create(Set_Uniforms uniform_setter, VAO_Link linker)
{
    GRAPHICS_ASSERT(uniform_setter != NULL, "cannot create GPU batch with a NULL uniform setter");
    GRAPHICS_ASSERT(linker != NULL, "cannot create GPU batch with a NULL linker");

    GPU_Batch b = (GPU_Batch){
        .vbo = vbo_create(NULL, 1, GL_DYNAMIC_DRAW);
        .vao = vao_create(),
        .uniform_setter = uniform_setter
    };

    linker(&b.vao, &b.vbo);
    GRAPHICS_TRACE("Created GPU batch (VAO %u, VBO %u)", (u64)b.vao.id, (u64)b.vbo.id);
    return b;
}

void gpu_batch_destroy(GPU_Batch* batch)
{
    GRAPHICS_ASSERT(batch != NULL, "Attempted to destroy a NULL Batch");
    GRAPHICS_TRACE("Destroyed GPU batch (VAO %u, VBO %u)", (u64)batch->vao.id, (u64)batch->vbo.id);

    vao_destroy(&batch->vao);
    vbo_destroy(&batch->vbo);
}

void gpu_batch_upload(GPU_Batch* gpu_batch, CPU_Batch* cpu_batch, void* uniform, Graphics_Program* program)
{
    GRAPHICS_ASSERT(cpu_batch != NULL, "CPU Batch is NULL");
    GRAPHICS_ASSERT(gpu_batch != NULL, "GPU Batch is NULL");
    GRAPHICS_ASSERT(uniform != NULL, "uniform is NULL");
    GRAPHICS_ASSERT(program != NULL, "Graphics program is NULL");

#ifdef DEBUG
    if (batch->instance_count > batch->highest_instance_count)
    {
        batch->highest_instance_count = batch->instance_count;
    }
#endif

    GRAPHICS_TRACE("GPU Batch upload %p (instances: %u, bytes: %u)", (void*)gpu_batch, cpu_batch->instance_count, buffer_length(cpu_batch->bytes));

    vao_bind(&gpu_batch->vao);
    vbo_bind(&gpu_batch->vbo);
    u64 size = buffer_length(cpu_batch->bytes);
    if (!vbo_fits(&gpu_batch->vbo, size))
    {
        vbo_orphan(&gpu_batch->vbo, size);
    }
    vbo_replace(&gpu_batch->vbo, batch->bytes, size);

    batch->uniform_setter(uniform, program);
}

