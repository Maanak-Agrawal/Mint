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
    GLenum usage;
} Mut_VBO;

/*
 *  Create a GL_ARRAY_BUFFER. If data is non-NULL, uploads size bytes via
 *  glBufferData; if data is NULL, no initial store is allocated (size is
 *  still recorded for capacity checks).
 */
Mut_VBO mut_vbo_create(const b8* data, const u64 size, const GLenum usage);

/*
 *  Delete the buffer object.
 */
void mut_vbo_destroy(Mut_VBO* vbo);

/*
 *  Bind as GL_ARRAY_BUFFER.
 */
void mut_vbo_bind(Mut_VBO* vbo);

/*
 *  Unbind GL_ARRAY_BUFFER (id 0).
 */
void mut_vbo_unbind();

/*
 *  Reallocate storage to size bytes with NULL data (orphan), update capacity.
 */
void mut_vbo_orphan(Mut_VBO* vbo, const u64 size);

/*
 *  Upload size bytes at offset 0 via glBufferSubData. Does not grow capacity.
 */
void mut_vbo_replace(Mut_VBO* vbo, const u8* data, const u64 size);

/*
 *  Upload size bytes at offset via glBufferSubData. Does not grow capacity.
 */
void mut_vbo_replace_offset(Mut_VBO* vbo, const u8* data, const u64 size, const u64 offset);

/*
 *  Non-zero if size fits in the tracked capacity.
 */
b8 mut_vbo_fits(Mut_VBO* vbo, u64 size); 
