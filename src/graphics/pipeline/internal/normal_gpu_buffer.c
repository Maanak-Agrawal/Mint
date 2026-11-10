#include "core/logger.h"
#include "graphics/gpu/graphics_program.h"
#include "graphics/pipeline/gpu_buffer.h"
#include "core/memory.h"
#include "data_structures/buffer.h"
#include "graphics/gpu/imut_vbo.h"
#include "graphics/gpu/vao.h"
#include "graphics/gpu/ebo.h"
#include "graphics/log.h"

#define GPU_BUFFER_REGIONS 3

struct Pipeline_GPU_Buffer
{
    Set_Uniforms uniform_setter;
    VAO_Link instance_linker;
    VAO vao;
    EBO ebo;
    IMut_VBO quad_vbo;
    IMut_VBO instance_vbo; 

    u64 region_capacity;
    u32 frame;
    GLsync fences[GPU_BUFFER_REGIONS];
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
        .quad_vbo = imut_vbo_create((u8*)(mesh.vertices),
                (u32)(mesh.vertex_count * sizeof(*mesh.vertices) * 2),
                0, 0
        ),
        .instance_vbo = imut_vbo_create(NULL, 256,
            GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT,
            GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_FLUSH_EXPLICIT_BIT
        )
    };
    imut_vbo_bind(&b->quad_vbo);
    quad_linker(&b->vao, 0);
    imut_vbo_bind(&b->instance_vbo);
    instance_linker(&b->vao, 0);

    GRAPHICS_TRACE("Created pipeline GPU buffer ebo=%u vao=%u quad_vbo=%u instance_vbo=%u instance_linker=%p uniform_setter=%p", b->ebo.id, b->vao.id, b->quad_vbo.id, b->instance_vbo.id, instance_linker, uniform_setter);
    return b;
}

// Doesnt reclaim the cpu-memory the buffer was using.
void pipeline_gpu_buffer_destroy(Pipeline_GPU_Buffer* buffer)
{
    GRAPHICS_ASSERT(buffer != NULL, "Attempted to destroy a NULL pipeline gpu buffer");
    GRAPHICS_TRACE("Destroyed pipeline GPU buffer ebo=%u vao=%u quad_vbo=%u instance_vbo=%u instance_linker=%p uniform_setter=%p", buffer->ebo.id, buffer->vao.id, buffer->quad_vbo.id, buffer->instance_vbo.id, buffer->instance_linker, buffer->uniform_setter);

    for (u32 i = 0; i < GPU_BUFFER_REGIONS; i++)
    {
        if (buffer->fences[i]) glDeleteSync(buffer->fences[i]);
    }
    vao_destroy(&buffer->vao);
    ebo_destroy(&buffer->ebo);
    imut_vbo_destroy(&buffer->quad_vbo);
    imut_vbo_destroy(&buffer->instance_vbo);
}

void pipeline_gpu_buffer_upload(Pipeline_GPU_Buffer* buffer, Frame_Draw_Data frame, u8 bytes_per_instance, Graphics_Program* program)
{
    GRAPHICS_ASSERT(buffer != NULL, "Attempted to upload data to NULL pipeline buffer");
    GRAPHICS_ASSERT(frame.draws != NULL, "Attempted to upload NULL data to pipeline buffer ebo=%u vao=%u quad_vbo=%u instance_vbo=%u instance_linker=%p uniform_setter=%p", buffer->ebo.id, buffer->vao.id, buffer->quad_vbo.id, buffer->instance_vbo.id, buffer->instance_linker, buffer->uniform_setter);

    if (frame.total_bytes == 0)
    {
        return;
    }

    if (frame.total_bytes > buffer->region_capacity)
    {
        u64 instances  = ((u64)(frame.total_bytes * 1.75) + bytes_per_instance - 1) / bytes_per_instance;
        u64 new_region = instances * bytes_per_instance;
        imut_vbo_resize(&buffer->instance_vbo, new_region * GPU_BUFFER_REGIONS);
        buffer->region_capacity = new_region;
        imut_vbo_bind(&buffer->instance_vbo);
        buffer->instance_linker(&buffer->vao, 0);

        // new buffer, old fences are useless
        for (u32 i = 0; i < GPU_BUFFER_REGIONS; i++)
        {
            if (buffer->fences[i]) { glDeleteSync(buffer->fences[i]); buffer->fences[i] = 0; }
        }
    }

    u32 region = buffer->frame++ % GPU_BUFFER_REGIONS;
    if (buffer->fences[region])
    {
        // flush flag ensures the fence command is actually submitted, otherwise a wait can hang
        glClientWaitSync(buffer->fences[region], GL_SYNC_FLUSH_COMMANDS_BIT, 1000000000ull); // 1s
        glDeleteSync(buffer->fences[region]);
        buffer->fences[region] = 0;
    }
    u64 region_offset = region * buffer->region_capacity;
    u64 base_instance = region_offset / bytes_per_instance;

    if (!imut_vbo_fits(&buffer->instance_vbo, frame.total_bytes))
    {
        // re-size creates an entirely new VBO, must re-link it.
        imut_vbo_resize(&buffer->instance_vbo, frame.total_bytes * 1.75);
        imut_vbo_bind(&buffer->instance_vbo);
        buffer->instance_linker(&buffer->vao, 0);
    }

    // so here, we basically just loop through once, accumulate a sum, and upload repeatedly
    Draw_Data* draw_data = frame.draws;
    u64 pushed_bytes = 0;
    u64 size = 0;
    for (u64 i = 0; i < buffer_length(draw_data); i++)
    {
        GRAPHICS_TRACE(
            "Draw[%u]: data=%p, instances=%u, bytes=%u",
            (u64)i,
            (void*)draw_data[i].instance_data,
            (u64)draw_data[i].instance_count,
            (u64)(draw_data[i].instance_count * bytes_per_instance)
        );
        size = draw_data[i].instance_count * bytes_per_instance;
        imut_vbo_upload(&buffer->instance_vbo, draw_data[i].instance_data, size, region_offset + pushed_bytes);
        pushed_bytes += size;
    }

    if (pushed_bytes == 0)
    {
        return;
    }
    imut_vbo_flush(&buffer->instance_vbo, pushed_bytes, region_offset);

    vao_bind(&buffer->vao);

    // start rendering data, accumulating the instance count as we go.
    u64 instances_drawn = 0;
    for (u64 i = 0; i < buffer_length(draw_data); i++)
    {
        buffer->uniform_setter(draw_data[i].uniform, program);
        glDrawElementsInstancedBaseInstance(GL_TRIANGLES, buffer->ebo.count, GL_UNSIGNED_INT, NULL, draw_data[i].instance_count, base_instance + instances_drawn);
        instances_drawn += draw_data[i].instance_count;
    }

    buffer->fences[region] = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
}
