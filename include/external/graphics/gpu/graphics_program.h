#pragma once
#include<glad/glad.h>
#include"allocators/arena.h"
#include"data_structures/hashmap.h"
#include"math/mat3.h"
#include"math/vec2.h"
#include"graphics/shader.h"

// Owns everything it holds.
typedef struct
{
    GLuint id;
    Shader* shader;
    Arena* allocator;
    Hashmap uniforms;
} Graphics_Program;


Graphics_Program graphics_program_create(Arena* allocator, Shader* shader);
void graphics_program_destroy(Graphics_Program* program);
void graphics_program_compile(Graphics_Program* program);
void graphics_program_bind(Graphics_Program* program);
void graphics_program_unbind();
GLuint graphics_program_find_uniform(Graphics_Program* program, char* uniform);
void graphics_program_set_uniformi(Graphics_Program* program, char* uniform, i32 data);
void graphics_program_set_uniformf(Graphics_Program* program, char* uniform, f32 data);
void graphics_program_set_uniform2f(Graphics_Program* program, char* uniform, Vec2 data);
void graphics_program_set_uniform_mat3(Graphics_Program* program, char* uniform, Mat3 data);
