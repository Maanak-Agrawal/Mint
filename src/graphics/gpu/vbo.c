#include"graphics/gpu/vbo.h"
#include"graphics/log.h"

VBO vbo_create(const b8* data,  const u64 size, const GLenum usage)
{
    VBO vbo = (VBO){
        .size = size,
        .usage = usage
    };

    glGenBuffers(1, &vbo.id);
    glBindBuffer(GL_ARRAY_BUFFER, vbo.id);
    GRAPHICS_TRACE(
        "Created VBO %u\n\tInitial size: %u bytes",
        (u64)vbo.id,
        size
    );

    if (data != NULL)
    {
        glBufferData(GL_ARRAY_BUFFER, size, data, usage);
        GRAPHICS_TRACE(
            "VBO %u upload\n\tBytes uploaded: %u\n\tPrevious capacity: 0\n\tNew capacity: %u\n\tMethod: glBufferData",
            (u64)vbo.id,
            size,
            size
        );
    }

    return vbo;
}

void vbo_destroy(VBO* vbo)
{
    GRAPHICS_TRACE("Deleting VBO %u", (u64)vbo->id);
    glDeleteBuffers(1, &vbo->id);
}

void vbo_bind(VBO* vbo)
{
    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
    GRAPHICS_TRACE("Bound VBO %u", (u64)vbo->id);
}

void vbo_unbind(VBO* vbo)
{
    (void)vbo;
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    GRAPHICS_TRACE("Unbound VBO");
}

void vbo_orphan(VBO* vbo, const u64 size)
{
    u64 old_size = (u64)vbo->size;
    vbo->size = size;
    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
    glBufferData(GL_ARRAY_BUFFER, size, NULL, vbo->usage);
    GRAPHICS_TRACE(
        "VBO %u orphan\n\tOld size: %u bytes\n\tNew size: %u bytes\n\tMethod: glBufferData",
        (u64)vbo->id,
        old_size,
        size
    );
}

void vbo_replace(VBO* vbo, const b8* data, const u64 size)
{
    u64 previous_capacity = (u64)vbo->size;
    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
    glBufferSubData(GL_ARRAY_BUFFER, 0, size, data);
    GRAPHICS_TRACE(
        "VBO %u upload\n\tBytes uploaded: %u\n\tPrevious capacity: %u\n\tNew capacity: %u\n\tMethod: glBufferSubData",
        (u64)vbo->id,
        size,
        previous_capacity,
        previous_capacity
    );
}

void vbo_replace_offset(VBO* vbo, const b8* data, const u64 size, const u64 offset)
{
    u64 previous_capacity = (u64)vbo->size;
    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
    glBufferSubData(GL_ARRAY_BUFFER, offset, size, data);
    GRAPHICS_TRACE(
        "VBO %u upload (offset %u)\n\tBytes uploaded: %u\n\tPrevious capacity: %u\n\tNew capacity: %u\n\tMethod: glBufferSubData",
        (u64)vbo->id,
        offset,
        size,
        previous_capacity,
        previous_capacity
    );
}

int vbo_fits(VBO* vbo, u64 size)
{
    return size <= vbo->size;
}
