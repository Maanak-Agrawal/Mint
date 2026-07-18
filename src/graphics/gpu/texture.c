#include"graphics/gpu/texture.h"

Texture texture_create_img(Image* image, GLenum wrap, GLenum filter)
{
    Texture tex = (Texture){0};
    glGenTextures(1, &tex.id);

    glActiveTexture(GL_TEXTURE31);
    glBindTexture(GL_TEXTURE_2D, tex.id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);

    tex.width = (u32)(image->width);
    tex.height = (u32)(image->height);
    tex.channels = (u32)(image->channels);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tex.width, tex.height, 0, image->channels == IMAGE_FORMAT_RGBA8 ? GL_RGBA : GL_RGB, GL_UNSIGNED_BYTE, image->bytes);

    return tex;
}

Texture texture_create_with_dim(u32 width, u32 height, GLenum wrap, GLenum filter)
{
    Texture tex = (Texture){
        .height = height,
        .width = width,
        .channels = 4
    };

    glGenTextures(1, &tex.id);
    glActiveTexture(GL_TEXTURE31);
    glBindTexture(GL_TEXTURE_2D, tex.id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA8, GL_UNSIGNED_BYTE, NULL);

    return tex;
}

void texture_destroy(Texture* texture)
{
    glDeleteTextures(1, &texture->id);
}

void texture_bind(Texture* texture, u32 slot)
{
    glActiveTexture(slot);
    glBindTexture(GL_TEXTURE_2D, texture->id);
}

void texture_unbind(Texture* texture)
{
    glBindTexture(GL_TEXTURE_2D, 0);
}

