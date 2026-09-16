#include"graphics/pipeline/internal/batch.h"
#include"data_structures/buffer.h"
#include<glad/glad.h>
#include"graphics/log.h"

Batch batch_create(Freelist* heap, void* uniform, Serialize serializer, Set_Uniforms uniform_setter, VAO_Link linker)
{
    GRAPHICS_ASSERT(heap != NULL, "cannot create batch with a NULL heap");
    GRAPHICS_ASSERT(uniform != NULL, "cannot create batch with a NULL uniform");
    GRAPHICS_ASSERT(serializer != NULL, "cannot create batch with a NULL serializer");
    GRAPHICS_ASSERT(uniform_setter != NULL, "cannot create batch with a NULL uniform setter");
    GRAPHICS_ASSERT(linker != NULL, "cannot create batch with a NULL linker");

    Batch b = (Batch){
        .vbo = vbo_create(NULL, 1, GL_DYNAMIC_READ),
        .vao = vao_create(),
        .serializer = serializer,
        .uniform_setter = uniform_setter,
        .instance_count = 0,
        .uniform = uniform
#ifdef DEBUG
        ,.highest_instance_count = 0
#endif
    };

    buffer_create(b.bytes, heap);
    linker(&b.vao, &b.vbo);
    GRAPHICS_TRACE("Created batch (VAO %u, VBO %u)", (u64)b.vao.id, (u64)b.vbo.id);
    return b;
}

void batch_destroy(Batch* batch)
{
    if (batch == NULL)
    {
        GRAPHICS_WARNING("Attempted to destroy a NULL Batch");
        return;
    }

    GRAPHICS_TRACE("Destroyed batch (VAO %u, VBO %u)", (u64)batch->vao.id, (u64)batch->vbo.id);
    vao_destroy(&batch->vao);
    vbo_destroy(&batch->vbo);
    buffer_destroy(batch->bytes);
}

void batch_reset(Batch* batch)
{
    if (batch == NULL)
    {
        GRAPHICS_WARNING("Attempted to reset a NULL Batch");
        return;
    }

    buffer_clear(batch->bytes);
    batch->instance_count = 0;
}

void batch_add(Batch* batch, void* instance)
{
    GRAPHICS_ASSERT(batch != NULL, "Batch is NULL");
    GRAPHICS_ASSERT(instance != NULL, "Instance is NULL");

    batch->serializer(instance, &batch->bytes);
    batch->instance_count++;

#ifdef DEBUG
    if (batch->instance_count > batch->highest_instance_count)
    {
        batch->highest_instance_count = batch->instance_count;
    }
#endif

}

void batch_upload(Batch* batch, Graphics_Program* program)
{
    GRAPHICS_ASSERT(batch != NULL, "Batch is NULL");
    GRAPHICS_ASSERT(program != NULL, "Graphics program is NULL");
    if (batch->instance_count == 0)
    {
        return;
    }

#ifdef DEBUG
    if (batch->instance_count > batch->highest_instance_count)
    {
        batch->highest_instance_count = batch->instance_count;
    }
#endif

    GRAPHICS_TRACE("Batch upload %p (instances: %u, bytes: %u)", (void*)batch, batch->instance_count, buffer_length(batch->bytes));

    vao_bind(&batch->vao);
    vbo_bind(&batch->vbo);
    u64 size = buffer_length(batch->bytes);
    if (!vbo_fits(&batch->vbo, size))
    {
        vbo_orphan(&batch->vbo, size);
    }
    vbo_replace(&batch->vbo, batch->bytes, size);

    batch->uniform_setter(batch->uniform, program);
}


