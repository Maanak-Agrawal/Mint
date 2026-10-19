#include"graphics/gpu/vao.h"
#include"graphics/log.h"
#include<stdint.h>

VAO vao_create()
{
    VAO vao = (VAO){0};
    glGenVertexArrays(1, &vao.id);
    GRAPHICS_TRACE("Created VAO %u", (u64)vao.id);
    glBindVertexArray(vao.id);
    return vao;
}

void vao_destroy(VAO* vao)
{
    GRAPHICS_TRACE("Destroying VAO (%p) %u", vao, (u64)vao->id);
    glDeleteVertexArrays(1, &(vao->id));
    vao->id = 0;
}

void vao_bind(VAO* vao)
{
    glBindVertexArray(vao->id);
    GRAPHICS_TRACE("Bound VAO (%p) %u", vao, (u64)vao->id);
}

void vao_unbind()
{
    glBindVertexArray(0);
    GRAPHICS_TRACE("Unbound currently bound VAO (if any)");
}

void vao_link_attrib(VAO* vao, const GLuint layout, const GLuint components, const GLenum type, const u64 stride, const void* offset)
{
    glBindVertexArray(vao->id);

    GRAPHICS_TRACE(
        "VAO (%p) %u attrib=%u components=%u type=%u stride=%u offset=%u pointer=glVertexAttribPointer divisor=0",
        vao,
        (u64)vao->id,
        (u64)layout,
        (u64)components,
        (u64)type,
        stride,
        (u64)(uintptr_t)offset
    );

    glVertexAttribPointer(layout, components, type, GL_FALSE, stride, offset);
    glEnableVertexAttribArray(layout);
}

void vao_link_attrib_i(VAO* vao, const GLuint layout, const GLuint components, const GLenum type, const u64 stride, const void* offset)
{
    glBindVertexArray(vao->id);

    GRAPHICS_TRACE(
        "VAO (%p) %u attrib=%u components=%u type=%u stride=%u offset=%u pointer=glVertexAttribIPointer divisor=0",
        vao,
        (u64)vao->id,
        (u64)layout,
        (u64)components,
        (u64)type,
        stride,
        (u64)(uintptr_t)offset
    );

    glVertexAttribIPointer(layout, components, type, stride, offset);
    glEnableVertexAttribArray(layout);
}

void vao_attrib_divisor(VAO* vao, const GLuint layout, const GLuint divisor)
{
    glBindVertexArray(vao->id);
    glVertexAttribDivisor(layout, divisor);
    GRAPHICS_TRACE("VAO (%p) %u attrib=%u divisor=%u", vao, (u64)vao->id, (u64)layout, (u64)divisor);
}
