#include"graphics/gpu/mut_vbo.h"
#include"graphics/log.h"

Mut_VBO mut_vbo_create(const b8* data,  const u64 size, const GLenum usage)
{
    Mut_VBO vbo = (Mut_VBO){
        .size = size,
        .usage = usage
    };

    glGenBuffers(1, &vbo.id);
    glBindBuffer(GL_ARRAY_BUFFER, vbo.id);
    GRAPHICS_TRACE("Created MUT VBO %u initial_size=%u bytes", (u64)vbo.id, size);

    if (data != NULL)
    {
        glBufferData(GL_ARRAY_BUFFER, size, data, usage);
        GRAPHICS_TRACE("MUT VBO %u initial upload bytes%u capacity=%u method=glBufferData", (u64)vbo.id, size, size);
    }

    return vbo;
}

void mut_vbo_destroy(Mut_VBO* vbo)
{
    GRAPHICS_TRACE("Deleting MUT VBO %u", (u64)vbo->id);
    glDeleteBuffers(1, &vbo->id);
}

void mut_vbo_bind(Mut_VBO* vbo)
{
    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
    GRAPHICS_TRACE("Bound MUT VBO %u", (u64)vbo->id);
}

void mut_vbo_unbind()
{
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    GRAPHICS_TRACE("Unbound MUT VBO");
}

void mut_vbo_orphan(Mut_VBO* vbo, const u64 size)
{
    u64 old_size = (u64)vbo->size;
    vbo->size = size;
    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
    glBufferData(GL_ARRAY_BUFFER, size, NULL, vbo->usage);
    GRAPHICS_TRACE("MUT VBO %u orphan old_size=%u bytes new_size=%u bytes method=glBufferData", (u64)vbo->id, old_size, size);
}

void mut_vbo_replace(Mut_VBO* vbo, const b8* data, const u64 size)
{
    u64 previous_capacity = (u64)vbo->size;
    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
    glBufferSubData(GL_ARRAY_BUFFER, 0, size, data);
    GRAPHICS_TRACE("MUT VBO %u upload bytes_uploaded=%u capacity=%u method=glBufferSubData", (u64)vbo->id, size, previous_capacity);
}

void mut_vbo_replace_offset(Mut_VBO* vbo, const b8* data, const u64 size, const u64 offset)
{
    u64 previous_capacity = (u64)vbo->size;
    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
    glBufferSubData(GL_ARRAY_BUFFER, offset, size, data);
    GRAPHICS_TRACE("MUT VBO %u upload (offset=%u) bytes_uploaded=%u capacity=%u method=glBufferSubData", (u64)vbo->id, offset, size, previous_capacity);
}

b8 mut_vbo_fits(Mut_VBO* vbo, u64 size)
{
    return size <= vbo->size;
}
