#include"graphics/gpu/fbo.h"
#include<glad/glad.h>

FBO fbo_create(u32 width, u32 height)
{
    FBO fbo = (FBO){
        .width = width,
        .height = height
    };
    glGenFramebuffers(1, &fbo.id);
    return fbo;
}

void fbo_destroy(FBO* fbo)
{
    glDeleteFramebuffers(1, &fbo->id);
}

void fbo_bind(FBO* fbo)
{
    glBindFramebuffer(GL_FRAMEBUFFER, fbo->id);
    glViewport(0, 0, fbo->width, fbo->height);
}

void fbo_unbind(FBO* fbo)
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void fbo_attach(FBO* fbo, Texture* texture)
{
    glBindFramebuffer(GL_FRAMEBUFFER, fbo->id);
    glViewport(0, 0, fbo->width, fbo->height);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture->id, 0);
    GLenum drawBuffers[1] = { GL_COLOR_ATTACHMENT10 };
    glDrawBuffers(1, drawBuffers);
}

