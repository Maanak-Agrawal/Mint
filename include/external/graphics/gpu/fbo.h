#pragma once
#include"graphics/gpu/texture.h"

/*
 *  Framebuffer object wrapper. Unused by the live rectangle render path.
 *  Create alone does not attach color/depth — incomplete until fbo_attach.
 */
typedef struct
{
    GLuint id;
    u32 width;
    u32 height;
} FBO;

/*
 *  Generate a framebuffer and store width/height (used by bind/attach viewport).
 */
FBO fbo_create(u32 width, u32 height);

/*
 *  Delete the framebuffer.
 */
void fbo_destroy(FBO* fbo);

/*
 *  Bind framebuffer and set viewport to FBO width/height.
 */
void fbo_bind(FBO* fbo);

/*
 *  Bind default framebuffer (0). Parameter unused.
 */
void fbo_unbind(FBO* fbo);

/*
 *  Attach texture as GL_COLOR_ATTACHMENT0 and set draw buffers.
 *  Does not call glCheckFramebufferStatus.
 */
void fbo_attach(FBO* fbo, Texture* texture);
