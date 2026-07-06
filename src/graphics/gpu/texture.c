#include"graphics/gpu/texture.h"
#include<stb_image.h>

Texture texture_create_file(const char* file_path, GLenum format, GLenum wrap, GLenum filter)
{
    Texture tex = (Texture){0};
    glGenTextures(1, &tex.id);

    glActiveTexture(GL_TEXTURE31);
    glBindTexture(GL_TEXTURE_2D, tex.id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);

    int h; 
    int w;
    int channels = 0;
    unsigned char* bytes = stbi_load(file_path, &w, &h, &channels, 0);
    if (bytes)
    {
        GLenum data_format = (channels == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, data_format, GL_UNSIGNED_BYTE, bytes);
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    tex.width = (u32)(w);
    tex.height = (u32)(h);
    tex.channels = (u32)(channels);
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

