#pragma once
#include<glad/glad.h>
#include"core/types.h"
typedef struct
{
    GLuint id;
    GLsizeiptr size;
    GLenum usage;
} VBO;

VBO vbo_create(const u8* data,  const u64 size, const GLenum usage);
void vbo_destroy(VBO* vbo);
void vbo_bind(VBO* vbo);
void vbo_unbind(VBO* vbo);
void vbo_orphan(VBO* vbo, const u64 size);
void vbo_replace(VBO* vbo, const u8* data, const u64 size);
void vbo_replace_offset(VBO* vbo, const u8* data, const u64 size, const u64 offset);
int vbo_fits(VBO* vbo, u64 size); 

