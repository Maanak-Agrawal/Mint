#include"graphics/pipeline/internal/batch.h"
#include<glad/glad.h>
#include"graphics/log.h"

Batch batch_create(Freelist* heap, void* uniform, Serialize serializer, Set_Uniforms uniform_setter, VAO_Link linker)
{
    Batch b = (Batch){
        .bytes = arr_create_custom(heap, u8, Array_Value, 16),
        .vbo = vbo_create(NULL, 1, GL_DYNAMIC_READ),
        .vao = vao_create(),
        .serializer = serializer,
        .uniform_setter = uniform_setter,
        .instance_count = 0,
        .uniform = uniform
#if defined(GRAPHICS_DEBUG) || defined(DEBUG)
        ,.highest_instance_count = 0
#endif
    };

    linker(&b.vao, &b.vbo);
    GRAPHICS_TRACE("Created batch %p (VAO %u, VBO %u)", (void*)&b, (u64)b.vao.id, (u64)b.vbo.id);
    return b;
}

void batch_destroy(Batch* batch)
{
    if (batch == NULL)
    {
        return;
    }

    vao_destroy(&batch->vao);
    vbo_destroy(&batch->vbo);
    array_destroy(batch->bytes);
}

void batch_reset(Batch* batch)
{
    if (batch == NULL)
    {
        return;
    }

    array_clear(batch->bytes);
    batch->instance_count = 0;
}

void batch_add(Batch* batch, void* instance)
{
    if (batch == NULL || instance == NULL)
    {
        return;
    }

    batch->serializer(instance, batch->bytes);
    batch->instance_count++;

#if defined(GRAPHICS_DEBUG) || defined(DEBUG)
    if (batch->instance_count > batch->highest_instance_count)
    {
        batch->highest_instance_count = batch->instance_count;
    }
#endif

}

void batch_upload(Batch* batch, Graphics_Program* program)
{
    if (batch == NULL || program == NULL || batch->instance_count == 0)
    {
        return;
    }
#if defined(GRAPHICS_DEBUG) || defined(DEBUG)
    if (batch->instance_count > batch->highest_instance_count)
    {
        batch->highest_instance_count = batch->instance_count;
    }
#endif

    GRAPHICS_TRACE("Batch upload %p (instances: %u, bytes: %u)", (void*)batch, batch->instance_count, batch->bytes->length);

    vao_bind(&batch->vao);
    vbo_bind(&batch->vbo);
    u64 size = batch->bytes->length;
    if (!vbo_fits(&batch->vbo, size))
    {
        vbo_orphan(&batch->vbo, size);
    }
    vbo_replace(&batch->vbo, batch->bytes->data, size);

    batch->uniform_setter(batch->uniform, program);
}


