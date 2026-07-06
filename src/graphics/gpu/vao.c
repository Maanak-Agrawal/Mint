#include"graphics/gpu/vao.h"

VAO vao_create()
{
    VAO vao = (VAO){0};
    glGenVertexArrays(1, &vao.id);   
    return vao;
}

void vao_destroy(VAO* vao)
{
    glGenVertexArrays(1, &(vao->id));
}

void vao_free(VAO* vao)
{
    glDeleteVertexArrays(1, &(vao->id));
}

void vao_bind(VAO* vao)
{
    glBindVertexArray(vao->id);
}

void vao_unbind()
{
    glBindVertexArray(0);
}

void vao_link_attrib(VAO* vao, const GLuint layout, const GLuint components, const GLenum type, const u64 stride, const void* offset)
{
    glBindVertexArray(vao->id);
    glVertexAttribPointer(layout, components, type, GL_FALSE, stride, offset);
    glEnableVertexAttribArray(layout);
}

void vao_attrib_divisor(VAO* vao, const GLuint layout, const GLuint divisor)
{
    glBindVertexArray(vao->id);
    glVertexAttribDivisor(layout, divisor);
}


