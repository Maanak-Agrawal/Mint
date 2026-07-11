#pragma once
#include"graphics/gpu/texture.h"

typedef struct
{
    GLuint id;
    u32 width;
    u32 height;
} FBO;

FBO fbo_create(u32 width, u32 height);
void fbo_destroy(FBO* fbo);
void fbo_bind(FBO* fbo);
void fbo_unbind(FBO* fbo);
void fbo_attach(FBO* fbo, Texture* texture);

