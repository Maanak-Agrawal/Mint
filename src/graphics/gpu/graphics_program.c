#include"graphics/gpu/graphics_program.h"
#include "allocators/arena.h"
#include"platform/file.h"
#include"core/hash.h"
#include"graphics/log.h"
#include<string.h>

void compile_errors(unsigned int id, char* type)
{
    GLint status = GL_FALSE;
    char info_log[4096];

    if (strcmp(type, "PROGRAM") == 0)
    {
        glGetProgramiv(id, GL_LINK_STATUS, &status);
        glGetProgramInfoLog(id, sizeof(info_log), NULL, info_log);

        if (status == GL_FALSE)
        {
            GRAPHICS_ERROR("Program link failed\n\tProgram ID: %u\n\tLog:\n%c", (u64)id, info_log);
        }
        else
        {
            GRAPHICS_INFO("Program linked successfully\n\tProgram ID: %u", (u64)id);
        }

    }
    else if (strcmp(type, "VALIDATE") == 0)
    {
        glValidateProgram(id);
        glGetProgramiv(id, GL_VALIDATE_STATUS, &status);
        glGetProgramInfoLog(id, sizeof(info_log), NULL, info_log);

        if (status == GL_FALSE)
        {
            GRAPHICS_ERROR("Program validation failed\n\tProgram ID: %u\n\tLog:\n%c", (u64)id, info_log);
        }
        else
        {
            GRAPHICS_INFO("Program validated successfully\n\tProgram ID: %u", (u64)id);
        }

    }
    else
    {
        glGetShaderiv(id, GL_COMPILE_STATUS, &status);
        glGetShaderInfoLog(id, sizeof(info_log), NULL, info_log);

        if (status == GL_FALSE)
        {
            GRAPHICS_ERROR(
                "Shader compilation failed\n\tShader ID: %u\n\tType: %c\n\tLog:\n%c",
                (u64)id,
                type,
                info_log
            );
        }
        else
        {
            GRAPHICS_INFO("Shader compiled successfully\n\tShader ID: %u\n\tType: %c", (u64)id, type);
        }

    }
}

Graphics_Program graphics_program_create(Arena* allocator, Mint_File_Handle* vertex_file, Mint_File_Handle* fragment_file)
{
    Graphics_Program program = (Graphics_Program){
        .fragment_file = fragment_file,
        .vertex_file = vertex_file,
        .allocator = allocator,
        .uniforms = hmap_create(char, GLuint, Hashmap_Owned, hashcstr, equalscstr)
    };

    program.id = glCreateProgram();

    GRAPHICS_INFO("Creating graphics program %u", (u64)program.id);

    return program;
}

void graphics_program_destroy(Graphics_Program* program)
{
    if (program == NULL)
    {
        return;
    }

    hashmap_destroy(&program->uniforms);
    GRAPHICS_TRACE("Unbinding graphics program before destroy");
    glUseProgram(0);
}

void graphics_program_compile(Graphics_Program* program)
{
    if (program == NULL)
    {
        return;
    }

    u64 mark = program->allocator->pos;
    glUseProgram(program->id);
    u64 shader_file_size = file_size(*program->vertex_file);
    char* vertex_code = arallocate_n(program->allocator, char, shader_file_size, MINT_ALLOCATION_ZERO);
    file_read(*program->vertex_file, vertex_code, shader_file_size);

    GLuint vertex_shader = glCreateShader(GL_VERTEX_SHADER);
    const char* vc = vertex_code;
    glShaderSource(vertex_shader, 1, &vc, NULL);
    glCompileShader(vertex_shader);
    compile_errors(vertex_shader, "VERTEX");

    shader_file_size = file_size(*program->fragment_file);
    char* fragment_code = arallocate_n(program->allocator, char, shader_file_size, MINT_ALLOCATION_ZERO);
    file_read(*program->fragment_file, fragment_code, shader_file_size);
    GRAPHICS_DEBUG("Fragment shader\n%c", fragment_code);

    GLuint fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);
    const char* fc = fragment_code;
    glShaderSource(fragment_shader, 1, &fc, NULL);
    glCompileShader(fragment_shader);
    compile_errors(fragment_shader, "FRAGMENT");

    glAttachShader(program->id, vertex_shader);
    glAttachShader(program->id, fragment_shader);
    glLinkProgram(program->id);
    compile_errors(program->id, "PROGRAM");
    compile_errors(program->id, "VALIDATE");

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    arena_popto(program->allocator, mark);
}

void graphics_program_bind(Graphics_Program* program)
{
    if (program == NULL)
    {
        return;
    }

    glUseProgram(program->id);
    GRAPHICS_TRACE("Bound graphics program %u", (u64)program->id);
}

void graphics_program_unbind()
{
    glUseProgram(0);
    GRAPHICS_TRACE("Unbound graphics program");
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

    GLint location = (GLint)graphics_program_find_uniform(program, uniform);
    GRAPHICS_TRACE(
        "Set uniform %c\n\tLocation: %i\n\tType: i32\n\tValue: %i",
        uniform,
        (i64)location,
        (i64)data
    );
    if (location == -1)
    {
        GRAPHICS_WARNING("Warning: uniform %c location is -1", uniform);
    }

    glUniform1i(location, data);
}

void graphics_program_set_uniformf(Graphics_Program* program, char* uniform, f32 data)
{
    if (program == NULL || uniform == NULL)
    {
        return;
    }

    GLint location = (GLint)graphics_program_find_uniform(program, uniform);
    GRAPHICS_TRACE(
        "Set uniform %c\n\tLocation: %i\n\tType: f32\n\tValue: %f",
        uniform,
        (i64)location,
        (f64)data
    );
    if (location == -1)
    {
        GRAPHICS_WARNING("Warning: uniform %c location is -1", uniform);
    }

    glUniform1f(location, data);
}

void graphics_program_set_uniform2f(Graphics_Program* program, char* uniform, Vec2 data)
{
    if (program == NULL || uniform == NULL)
    {
        return;
    }

    GLint location = (GLint)graphics_program_find_uniform(program, uniform);
    GRAPHICS_TRACE(
        "Set uniform %c\n\tLocation: %i\n\tType: vec2\n\tValue: (%f, %f)",
        uniform,
        (i64)location,
        (f64)data.x,
        (f64)data.y
    );
    if (location == -1)
    {
        GRAPHICS_WARNING("Warning: uniform %c location is -1", uniform);
    }

    glUniform2f(location, data.x, data.y);
}

void graphics_program_set_uniform_mat3(Graphics_Program* program, char* uniform, Mat3 data)
{
    if (program == NULL || uniform == NULL)
    {
        return;
    }

    GLint location = (GLint)graphics_program_find_uniform(program, uniform);
    GRAPHICS_TRACE(
        "Set uniform %c\n\tLocation: %i\n\tType: mat3\n\tValue: [%f, %f, %f, %f, %f, %f, %f, %f, %f]",
        uniform,
        (i64)location,
        (f64)data.data[0], (f64)data.data[1], (f64)data.data[2],
        (f64)data.data[3], (f64)data.data[4], (f64)data.data[5],
        (f64)data.data[6], (f64)data.data[7], (f64)data.data[8]
    );
    if (location == -1)
    {
        GRAPHICS_WARNING("Warning: uniform %c location is -1", uniform);
    }

    glUniformMatrix3fv(location, 1, GL_FALSE, data.data);
}
