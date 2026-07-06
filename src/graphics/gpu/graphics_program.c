#include"graphics/gpu/graphics_program.h"
#include"allocators/generic_allocator.h"
#include "core/file.h"
#include"core/hash.h"
#include "core/memory.h"
#include"data_structures/hashmap.h"

void compile_errors(unsigned int shader, char* type)
{
    GLint compiled;
    char info_log[1024];
    if (strcmp(type, "PROGRAM") == 0)
    {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    }
    else
    {
        glGetProgramiv(shader, GL_LINK_STATUS, &compiled);
    }
    if (compiled == GL_FALSE)
    {
        glGetShaderInfoLog(shader, 1024, NULL, info_log);
        // Add logging as well
    }
}


Graphics_Program graphics_program_create(Generic_Allocator* allocator, Mint_File_Handle* vertex_file, Mint_File_Handle* fragment_file)
{
    Graphics_Program program = (Graphics_Program){
        .fragment_file = fragment_file,
        .vertex_file = vertex_file,
        .allocator = allocator,
        .uniforms = hmap_create(char, GLuint, Hashmap_Owned, hashcstr, equalscstr)
    };

    program.id = glCreateProgram();

    return program;
}

void graphics_program_destroy(Graphics_Program* program)
{
    if (program == NULL)
    {
        return;
    }

    hashmap_destroy(&program->uniforms);
    glUseProgram(0);
}

void graphics_program_compile(Graphics_Program* program)
{
    if (program == NULL)
    {
        return;
    }

    glUseProgram(program->id);
    char* vertex_code = allocate(program->allocator, char, MINT_ALLOCATION_ZERO);
    file_read(*program->vertex_file, vertex_code, file_size(*program->vertex_file));

    GLuint vertex_shader = glCreateShader(GL_VERTEX_SHADER);
    const char* vc = vertex_code;
    glShaderSource(vertex_shader, 1, &vc, NULL);
    glCompileShader(vertex_shader);
    compile_errors(vertex_shader, "VERTEX");


    char* fragment_code = allocate(program->allocator, char, MINT_ALLOCATION_ZERO);
    file_read(*program->fragment_file, fragment_code, file_size(*program->vertex_file));

    GLuint fragment_shader = glCreateShader(GL_VERTEX_SHADER);
    const char* fc = fragment_code;
    glShaderSource(fragment_shader, 1, &vc, NULL);
    glCompileShader(fragment_shader);
    compile_errors(fragment_shader, "FRAGMENT");

    glAttachShader(program->id, vertex_shader);
    glAttachShader(program->id, fragment_shader);
    glLinkProgram(program->id);

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    generic_free(program->allocator, (b8*)vertex_code);
    generic_free(program->allocator, (b8*)fragment_code);
}

void graphics_program_bind(Graphics_Program* program)
{
    if (program == NULL)
    {
        return;
    }

    glUseProgram(program->id);
}

void graphics_program_unbind()
{
    glUseProgram(0);
}

GLuint graphics_program_find_uniform(Graphics_Program* program, char* uniform)
{
    if (program == NULL || uniform == NULL)
    {
        return -1;
    }

    GLuint* value = (GLuint*)(hashmap_get(&program->uniforms, uniform));
    if (value != NULL)
    {
        return *value;
    }
    else
    {
        GLuint uniform_id = glGetUniformLocation(program->id, uniform);
        hashmap_put(&program->uniforms, uniform, &uniform_id, NULL);
        return uniform_id;
    }

}

void graphics_program_set_uniformi(Graphics_Program* program, char* uniform, i32 data)
{
    if (program == NULL || uniform == NULL)
    {
        return;
    }
    glUniform1i(graphics_program_find_uniform(program, uniform), data);
}

void graphics_program_set_uniformf(Graphics_Program* program, char* uniform, f32 data)
{
    if (program == NULL || uniform == NULL)
    {
        return;
    }
    glUniform1f(graphics_program_find_uniform(program, uniform), data);
}

void graphics_program_set_uniform2f(Graphics_Program* program, char* uniform, Vec2 data)
{
    if (program == NULL || uniform == NULL)
    {
        return;
    }

    glUniform2f(graphics_program_find_uniform(program, uniform), data.x, data.y);
}

