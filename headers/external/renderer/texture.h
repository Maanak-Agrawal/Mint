#pragma once
#include<glad/glad.h>
#include"core/types.h"

typedef struct
{
    GLuint id;
    u32 width;
    u32 height;
    u32 channels;
} Texture;

Texture texture_create_file(const char* file, GLenum format, GLenum wrap, GLenum filter);
Texture texture_create_dim(u16 width, u16 height, GLenum wrap, GLenum filter);
void texture_destroy(Texture* texture);
void texture_bind(Texture* texture, u32 slot);
void texture_unbind(Texture* texture);

