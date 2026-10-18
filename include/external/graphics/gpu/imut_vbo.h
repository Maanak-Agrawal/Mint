#pragma once
#include<glad/glad.h>
#include"core/types.h"

/*
 *  Array-buffer wrapper: GL id, tracked capacity (bytes), and usage hint.
 */
typedef struct
{
    GLuint id;
    GLsizeiptr size;
    GLbitfield storage_flags;
    GLbitfield mapping_flags;
    void* mapping;
} IMut_VBO;

/*
 *  Create a GL_ARRAY_BUFFER. If data is non-NULL, uploads size bytes via
 *  glBufferStorage, if data is NULL, a block size bytes is allocated.
 */
IMut_VBO imut_vbo_create(const b8* data, const u64 size, const GLbitfield storage_flags, const GLbitfield mapping_flags);

/*
 *  Delete the buffer object & unmap the mapping.
 */
void imut_vbo_destroy(IMut_VBO* vbo);

/*
 *  Bind as GL_ARRAY_BUFFER.
 */
void imut_vbo_bind(IMut_VBO* vbo);

/*
 *  Unbind GL_ARRAY_BUFFER (id 0).
 */
void imut_vbo_unbind();

/*
 *  "Grows" vbo's buffer and wipes allocation.
 *  Actually is destroying the passed in VBO, and re-initializing a new one with a larger size.
 */
void imut_vbo_resize(IMut_VBO* vbo, const u64 size);

/*
 *  Fails if `size + offset > vbo->size`
 *  runs memcpy(mapping + offset, data, size)
 */
void imut_vbo_upload(IMut_VBO* vbo, const u8* data, const u64 size, const u64 offset);

/*
 * Flushes memory so the GPU can view the changes
 */
void imut_vbo_flush(IMut_VBO* vbo, const u64 size, const u64 offset);

/*
 *  true if size <= vbo->size
 */
b8 imut_vbo_fits(IMut_VBO* vbo, u64 size); 

