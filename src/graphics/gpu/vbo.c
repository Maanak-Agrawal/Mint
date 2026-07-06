#include"graphics/gpu/vbo.h"

VBO vbo_create(const b8* data,  const u64 size, const GLenum usage)
{
    VBO vbo = (VBO){
        .size = size,
        .usage = usage
    };

    glGenBuffers(1, &vbo.id);
    glBindBuffer(GL_ARRAY_BUFFER, vbo.id);
    if (data != NULL)
    {
        glBufferData(GL_ARRAY_BUFFER, size, data, usage);
    }
    return vbo;
}

void vbo_destroy(VBO* vbo)
{
    glDeleteBuffers(1, &vbo->id);
}

void vbo_bind(VBO* vbo)
{
    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
}

void vbo_unbind(VBO* vbo)
{
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void vbo_orphan(VBO* vbo, const u64 size)
{
    vbo->size = size;
    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
    glBufferData(GL_ARRAY_BUFFER, size, NULL, vbo->usage);
}

void vbo_replace(VBO* vbo, const b8* data, const u64 size)
{
    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
    glBufferSubData(GL_ARRAY_BUFFER, 0, size, data);
}

void vbo_replace_offset(VBO* vbo, const b8* data, const u64 size, const u64 offset)
{
    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
    glBufferSubData(GL_ARRAY_BUFFER, offset, size, data);
}

int vbo_fits(VBO* vbo, u64 size)
{
    return size <= vbo->size;
}
