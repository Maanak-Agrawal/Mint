#include"graphics/gpu/fbo.h"
#include"core/logger.h"
#include<glad/glad.h>

FBO fbo_create(u32 width, u32 height)
{
    FBO fbo = (FBO){
        .width = width,
        .height = height
    };
    glGenFramebuffers(1, &fbo.id);
    GRAPHICS_LOG("Created FBO %u (%ux%u)", (u64)fbo.id, (u64)width, (u64)height);
    return fbo;
}

void fbo_destroy(FBO* fbo)
{
    GRAPHICS_LOG("Deleting FBO %u", (u64)fbo->id);
    glDeleteFramebuffers(1, &fbo->id);
}

void fbo_bind(FBO* fbo)
{
    glBindFramebuffer(GL_FRAMEBUFFER, fbo->id);
    glViewport(0, 0, fbo->width, fbo->height);
    GRAPHICS_LOG("Bound FBO %u", (u64)fbo->id);
}

void fbo_unbind(FBO* fbo)
{
    (void)fbo;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    GRAPHICS_LOG("Unbound FBO");
}

void fbo_attach(FBO* fbo, Texture* texture)
{
    glBindFramebuffer(GL_FRAMEBUFFER, fbo->id);
    glViewport(0, 0, fbo->width, fbo->height);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture->id, 0);
    GLenum drawBuffers[1] = { GL_COLOR_ATTACHMENT10 };
    glDrawBuffers(1, drawBuffers);
    GRAPHICS_LOG(
        "Attached texture %u to FBO %u (color attachment 0)",
        (u64)texture->id,
        (u64)fbo->id
    );
}
