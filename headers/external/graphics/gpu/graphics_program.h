#pragma once
#include<glad/glad.h>
#include"allocators/arena.h"
#include"data_structures/hashmap.h"
#include"core/file.h"
#include"core/math/mat3.h"
#include"core/math/vec2.h"

// Owns everything it holds.
typedef struct
{
    GLuint id;
    Mint_File_Handle* vertex_file;
    Mint_File_Handle* fragment_file;
    Arena* allocator;
    Hashmap uniforms;
} Graphics_Program;


Graphics_Program graphics_program_create(Arena* allocator, Mint_File_Handle* vertex_file, Mint_File_Handle* fragment_file);
void graphics_program_destroy(Graphics_Program* program);
void graphics_program_compile(Graphics_Program* program);
void graphics_program_bind(Graphics_Program* program);
void graphics_program_unbind();
GLuint graphics_program_find_uniform(Graphics_Program* program, char* uniform);
void graphics_program_set_uniformi(Graphics_Program* program, char* uniform, i32 data);
void graphics_program_set_uniformf(Graphics_Program* program, char* uniform, f32 data);
void graphics_program_set_uniform2f(Graphics_Program* program, char* uniform, Vec2 data);
void graphics_program_set_uniform_mat3(Graphics_Program* program, char* uniform, Mat3 data);
