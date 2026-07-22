#pragma once
#include<glad/glad.h>
#include"allocators/arena.h"
#include"data_structures/hashmap.h"
#include"math/mat3.h"
#include"math/vec2.h"
#include"graphics/shader.h"

/*
 *  Linked GL program plus Shader* (File Center–owned; not freed here),
 *  scratch Arena* for compile-time source reads, and a location cache map.
 *  Does not own the Shader or Arena — only the GL program id and uniforms map.
 */
typedef struct
{
    GLuint id;
    Shader* shader;
    Arena* allocator;
    Hashmap uniforms;
} Graphics_Program;

/*
 *  Create an empty GL program and uniform location cache. Does not compile.
 */
Graphics_Program graphics_program_create(Arena* allocator, Shader* shader);

/*
 *  Clear the uniform map and delete the GL program. Does not free Shader/Arena.
 */
void graphics_program_destroy(Graphics_Program* program);

b8 graphics_program_relink(Graphics_Program* program);

/*
 *  Read vert/frag from Shader file handles into allocator scratch, compile,
 *  link, and validate. Returns true only if both shaders and link succeed.
 *  On a full compile attempt, clears shader->dirty and pops scratch to mark.
 */
b8 graphics_program_compile(Graphics_Program* program);

/*
 *  glUseProgram(program->id).
 */
void graphics_program_bind(Graphics_Program* program);

/*
 *  glUseProgram(0).
 */
void graphics_program_unbind();

/*
 *  Cached glGetUniformLocation; stores locations in the uniforms map.
 *  Returns (GLuint)-1 style sentinel when program/uniform is NULL.
 */
GLuint graphics_program_find_uniform(Graphics_Program* program, char* uniform);

/*
 *  Set a named int/float/vec2/mat3 uniform (program must be bound for effect).
 *  Mat3 uploaded with GL_FALSE (column-major).
 */
void graphics_program_set_uniformi(Graphics_Program* program, char* uniform, i32 data);
void graphics_program_set_uniformf(Graphics_Program* program, char* uniform, f32 data);
void graphics_program_set_uniform2f(Graphics_Program* program, char* uniform, Vec2 data);
void graphics_program_set_uniform_mat3(Graphics_Program* program, char* uniform, Mat3 data);

