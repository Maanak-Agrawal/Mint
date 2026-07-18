#pragma once
#include<glad/glad.h>
#include"core/types.h"

/*
 *  Element array buffer: GL id and index count (size / sizeof(u32) at create).
 */
typedef struct
{
    GLuint id;
    u32 count;
} EBO;

/*
 *  Create and upload a GL_ELEMENT_ARRAY_BUFFER (size is bytes; usage is a
 *  GLenum draw/read hint). count = size / sizeof(u32).
 */
EBO ebo_create(const void* data, u32 size, u32 usage);

/*
 *  Delete the buffer. No-op if ebo is NULL.
 */
void ebo_destroy(EBO* ebo);

/*
 *  Bind as GL_ELEMENT_ARRAY_BUFFER. With a VAO bound, this records the EBO
 *  into that VAO (core-profile semantics).
 */
void ebo_bind(EBO* ebo);

/*
 *  Unbind element array buffer (id 0).
 */
void ebo_unbind();
