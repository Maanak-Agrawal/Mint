#pragma once
#include<glad/glad.h>
#include"core/types.h"
#include"graphics/image.h"

typedef struct
{
    GLuint id;
    u32 width;
    u32 height;
    u32 channels;
} Texture;

Texture texture_create_img(Image* image, GLenum wrap, GLenum filter);
Texture texture_create_with_dim(u32 width, u32 height, GLenum wrap, GLenum filter);
void texture_destroy(Texture* texture);
void texture_bind(Texture* texture, u32 slot);
void texture_unbind(Texture* texture);

