#include"graphics/gpu/vao.h"
#include"graphics/log.h"
#include<stdint.h>

VAO vao_create()
{
    VAO vao = (VAO){0};
    glGenVertexArrays(1, &vao.id);
    GRAPHICS_TRACE("Created VAO %u", (u64)vao.id);
    return vao;
}

void vao_destroy(VAO* vao)
{
    GRAPHICS_TRACE("Destroying VAO %u", (u64)vao->id);
    glDeleteVertexArrays(1, &(vao->id));
    vao->id = 0;
}

void vao_bind(VAO* vao)
{
    glBindVertexArray(vao->id);
    GRAPHICS_TRACE("Bound VAO %u", (u64)vao->id);
}

void vao_unbind()
{
    glBindVertexArray(0);
    GRAPHICS_TRACE("Unbound VAO");
}

void vao_link_attrib(VAO* vao, const GLuint layout, const GLuint components, const GLenum type, const u64 stride, const void* offset)
{
    glBindVertexArray(vao->id);

    GRAPHICS_TRACE(
        "VAO %u\n\tAttrib %u\n\tComponents: %u\n\tType: %u\n\tStride: %u\n\tOffset: %u\n\tPointer: glVertexAttribPointer\n\tDivisor: 0",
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
        "VAO %u\n\tAttrib %u\n\tComponents: %u\n\tType: %u\n\tStride: %u\n\tOffset: %u\n\tPointer: glVertexAttribIPointer\n\tDivisor: 0",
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
    GRAPHICS_TRACE("VAO %u\n\tAttrib %u\n\tDivisor: %u", (u64)vao->id, (u64)layout, (u64)divisor);
}
