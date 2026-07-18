#pragma once
#include<glad/glad.h>
#include"core/types.h"

typedef struct 
{
    GLuint id;
} VAO;

VAO vao_create();
void vao_destroy(VAO* vao);
void vao_bind(VAO* vao);
void vao_unbind();
void vao_link_attrib(VAO* vao, const GLuint layout, const GLuint numComponents, const GLenum type, const u64 stride, const void* offset);
void vao_link_attrib_i(VAO* vao, const GLuint layout, const GLuint numComponents, const GLenum type, const u64 stride, const void* offset);
void vao_attrib_divisor(VAO* vao, const GLuint layout, const GLuint divisor);
