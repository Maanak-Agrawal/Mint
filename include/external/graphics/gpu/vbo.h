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
} VBO;

/*
 *  Create a GL_ARRAY_BUFFER. If data is non-NULL, uploads size bytes via
 *  glBufferData; if data is NULL, no initial store is allocated (size is
 *  still recorded for capacity checks).
 */
VBO vbo_create(const u8* data,  const u64 size, const GLenum usage);

/*
 *  Delete the buffer object.
 */
void vbo_destroy(VBO* vbo);

/*
 *  Bind as GL_ARRAY_BUFFER.
 */
void vbo_bind(VBO* vbo);

/*
 *  Unbind GL_ARRAY_BUFFER (id 0). Parameter unused.
 */
void vbo_unbind(VBO* vbo);

/*
 *  Reallocate storage to size bytes with NULL data (orphan), update capacity.
 */
void vbo_orphan(VBO* vbo, const u64 size);

/*
 *  Upload size bytes at offset 0 via glBufferSubData. Does not grow capacity.
 */
void vbo_replace(VBO* vbo, const u8* data, const u64 size);

/*
 *  Upload size bytes at offset via glBufferSubData. Does not grow capacity.
 */
void vbo_replace_offset(VBO* vbo, const u8* data, const u64 size, const u64 offset);

/*
 *  Non-zero if size fits in the tracked capacity.
 */
int vbo_fits(VBO* vbo, u64 size); 
