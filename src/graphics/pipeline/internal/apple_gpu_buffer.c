#include"graphics/pipeline/gpu_buffer.h"
#include "core/memory.h"
#include "data_structures/buffer.h"
#include "graphics/gpu/mut_vbo.h"
#include "graphics/gpu/vao.h"
#include "graphics/gpu/ebo.h"
#include"graphics/log.h"

struct Pipeline_GPU_Buffer
{
    Set_Uniforms uniform_setter;
    VAO_Link instance_linker;
    VAO vao;
    EBO ebo;
    Mut_VBO quad_vbo;
    Mut_VBO instance_vbo; 
};

Pipeline_GPU_Buffer* pipeline_gpu_buffer_create(Mesh mesh, Set_Uniforms uniform_setter, VAO_Link quad_linker, VAO_Link instance_linker)
{
    GRAPHICS_ASSERT(uniform_setter != NULL, "cannot create pipeline GPU buffer with a NULL uniform setter");
    GRAPHICS_ASSERT(quad_linker != NULL, "cannot create pipeline GPU buffer with a NULL quad linker");
    GRAPHICS_ASSERT(instance_linker != NULL, "cannot create pipeline GPU buffer with a NULL instance linker");

    Pipeline_GPU_Buffer* b = (Pipeline_GPU_Buffer*)(arena_alloc(memory_context.persistent_arena, sizeof(Pipeline_GPU_Buffer), alignof(Pipeline_GPU_Buffer), MINT_ALLOCATION_NONE));

    *b = (Pipeline_GPU_Buffer){
        .uniform_setter = uniform_setter,
        .instance_linker = instance_linker,
        .vao = vao_create(),
        .ebo = ebo_create(mesh.vertex_indices,
                          (u32)(mesh.index_count * sizeof(u32)),
                          GL_STATIC_DRAW
                          ),
        .quad_vbo = mut_vbo_create((u8*)(mesh.vertices),
                (u32)(mesh.vertex_count * sizeof(*mesh.vertices) * 2),
                GL_STATIC_DRAW),
        .instance_vbo = mut_vbo_create(NULL, 0, GL_DYNAMIC_DRAW)
    };
    mut_vbo_bind(&b->quad_vbo);
    quad_linker(&b->vao, 0);
    mut_vbo_bind(&b->instance_vbo);
    instance_linker(&b->vao, 0);

    GRAPHICS_TRACE("Created pipeline GPU buffer ebo=%u vao=%u quad_vbo=%u instance_vbo=%u instance_linker=%p uniform_setter=%p", b->ebo.id, b->vao.id, b->quad_vbo.id, b->instance_vbo.id, instance_linker, uniform_setter);
    return b;
}

// Doesnt reclaim the cpu-memory the buffer was using.
void pipeline_gpu_buffer_destroy(Pipeline_GPU_Buffer* buffer)
{
    GRAPHICS_ASSERT(buffer != NULL, "Attempted to destroy a NULL pipeline gpu buffer");
    GRAPHICS_TRACE("Destroyed pipeline GPU buffer ebo=%u vao=%u quad_vbo=%u instance_vbo=%u instance_linker=%p uniform_setter=%p", buffer->ebo.id, buffer->vao.id, buffer->quad_vbo.id, buffer->instance_vbo.id, buffer->instance_linker, buffer->uniform_setter);

    vao_destroy(&buffer->vao);
    ebo_destroy(&buffer->ebo);
    mut_vbo_destroy(&buffer->quad_vbo);
    mut_vbo_destroy(&buffer->instance_vbo);
}

void pipeline_gpu_buffer_upload(Pipeline_GPU_Buffer* buffer, Frame_Draw_Data frame, u8 bytes_per_instance)
{
    GRAPHICS_ASSERT(buffer != NULL, "Attempted to upload data to NULL pipeline buffer");
    GRAPHICS_ASSERT(frame.draws != NULL, "Attempted to upload NULL data to pipeline buffer ebo=%u vao=%u quad_vbo=%u instance_vbo=%u instance_linker=%p uniform_setter=%p", buffer->ebo.id, buffer->vao.id, buffer->quad_vbo.id, buffer->instance_vbo.id, buffer->instance_linker, buffer->uniform_setter);

    if (!mut_vbo_fits(&buffer->instance_vbo, frame.total_bytes))
    {
        mut_vbo_orphan(&buffer->instance_vbo, frame.total_bytes * 1.5);
    }

    // get all data on GPU:
    Draw_Data* draw_data = frame.draws;
    u64 pushed_bytes = 0;
    u64 size = 0;
    for (u64 i = 0; i < buffer_length(draw_data); i++)
    {
        size = draw_data[i].instance_count * bytes_per_instance;
        mut_vbo_replace_offset(&buffer->instance_vbo, draw_data[i].instance_data, size, pushed_bytes);
        pushed_bytes += size;
    }

    // start rendering data, accumulating the instance count as we go.
    u64 instances_drawn = 0;
    for (u64 i = 0; i < buffer_length(draw_data); i++)
    {
        if (instances_drawn > 0)
        {
            buffer->instance_linker(&buffer->vao, instances_drawn);
        }
        glDrawElementsInstanced(GL_TRIANGLES, buffer->ebo.count, GL_UNSIGNED_INT, NULL, draw_data[i].instance_count);
        instances_drawn += draw_data[i].instance_count;
    }
}
