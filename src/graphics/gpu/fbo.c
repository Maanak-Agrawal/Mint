#include"graphics/gpu/fbo.h"
#include"graphics/log.h"
#include<glad/glad.h>

FBO fbo_create(u32 width, u32 height)
{
    FBO fbo = (FBO){
        .width = width,
        .height = height
    };
    glGenFramebuffers(1, &fbo.id);
    GRAPHICS_TRACE("Created FBO %u (%ux%u)", (u64)fbo.id, (u64)width, (u64)height);
    return fbo;
}

void fbo_destroy(FBO* fbo)
{
    if (fbo == NULL)
    {
        GRAPHICS_WARNING("attempted to destroy a NULL FBO");
        return;
    }
    GRAPHICS_TRACE("Deleting FBO (%p) %u", fbo, (u64)fbo->id);
    glDeleteFramebuffers(1, &fbo->id);
}

void fbo_bind(FBO* fbo)
{
    glBindFramebuffer(GL_FRAMEBUFFER, fbo->id);
    glViewport(0, 0, fbo->width, fbo->height);
    GRAPHICS_TRACE("Bound FBO (%p) %u", fbo, (u64)fbo->id);
}

void fbo_unbind()
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    GRAPHICS_TRACE("Unbound FBO");
}

void fbo_attach(FBO* fbo, Texture* texture)
{
    GRAPHICS_ASSERT(fbo != NULL, "cannot attach texture to a NULL FBO");
    GRAPHICS_ASSERT(texture != NULL, "cannot attach a NULL texture to FBO (%p) %u", fbo, (u64)fbo->id);
    GRAPHICS_ASSERT(fbo->width >= texture->width && fbo->height >= texture->height, "FBO (%p) %u (%ux%u) is smaller than texture %u (%ux%u)", fbo, (u64)fbo->id, (u64)fbo->width, (u64)fbo->height, (u64)texture->id, (u64)texture->width, (u64)texture->height);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo->id);
    glViewport(0, 0, fbo->width, fbo->height);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture->id, 0);
    GLenum drawBuffers[1] = { GL_COLOR_ATTACHMENT0 };
    glDrawBuffers(1, drawBuffers);
    GRAPHICS_TRACE("Attached texture %u to FBO %u (color attachment 0)", (u64)texture->id, (u64)fbo->id);
}
