#pragma once
#include<glad/glad.h>
#include"core/types.h"
#include"graphics/image.h"

/*
 *  2D texture wrapper. Unused by the live rectangle render path.
 */
typedef struct
{
    GLuint id;
    u32 width;
    u32 height;
    u32 channels;
} Texture;

/*
 *  Upload Image pixels to a new GL_TEXTURE_2D. Binds unit GL_TEXTURE31 during
 *  create. RGB vs RGBA from Image_Channels. No null/bytes checks; no mipmap gen.
 */
Texture texture_create_img(Image* image, GLenum wrap, GLenum filter);

/*
 *  Allocate an empty RGBA8 texture of the given size (NULL pixel data).
 *  Binds unit GL_TEXTURE31 during create.
 */
Texture texture_create_with_dim(u32 width, u32 height, GLenum wrap, GLenum filter);

/*
 *  Delete the texture object.
 */
void texture_destroy(Texture* texture);

/*
 *  Activate slot then bind texture. Caller must pass GL_TEXTURE0+n (not an index).
 */
void texture_bind(Texture* texture, u32 slot);

/*
 *  Unbind GL_TEXTURE_2D on the current active unit (id 0).
 */
void texture_unbind(Texture* texture);
