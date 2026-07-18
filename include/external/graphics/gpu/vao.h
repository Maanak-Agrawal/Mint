#pragma once
#include<glad/glad.h>
#include"core/types.h"

/*
 *  OpenGL vertex array object wrapper (GLuint id).
 */
typedef struct 
{
    GLuint id;
} VAO;

/*
 *  Generate a VAO.
 */
VAO vao_create();

/*
 *  Delete the VAO and zero id.
 */
void vao_destroy(VAO* vao);

/*
 *  Bind this VAO (glBindVertexArray).
 */
void vao_bind(VAO* vao);

/*
 *  Bind VAO 0.
 */
void vao_unbind();

/*
 *  Enable a float/normalized attrib via glVertexAttribPointer.
 *  Caller must have the matching VBO bound; binds this VAO first.
 */
void vao_link_attrib(VAO* vao, const GLuint layout, const GLuint numComponents, const GLenum type, const u64 stride, const void* offset);

/*
 *  Enable an integer attrib via glVertexAttribIPointer (e.g. instance depth).
 *  Caller must have the matching VBO bound; binds this VAO first.
 */
void vao_link_attrib_i(VAO* vao, const GLuint layout, const GLuint numComponents, const GLenum type, const u64 stride, const void* offset);

/*
 *  Set vertex attrib divisor for instancing (binds this VAO first).
 */
void vao_attrib_divisor(VAO* vao, const GLuint layout, const GLuint divisor);
