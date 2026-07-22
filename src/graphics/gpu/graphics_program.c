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
                (u64)id, type, info_log
            );
        }
        else
        {
            GRAPHICS_INFO("Shader compiled successfully\n\tShader ID: %u\n\tType: %c", (u64)id, type);
        }

    }
}

Graphics_Program graphics_program_create(Arena* allocator, Shader* shader)
{
    Graphics_Program program = (Graphics_Program){
        .shader = shader,
        .allocator = allocator,
        .uniforms = hmap_create(char*, GLuint, Hashmap_Owned, hashcstr, equalscstr)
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
    if (program->id != 0)
    {
        glDeleteProgram(program->id);
        program->id = 0;
    }
}

b8 graphics_program_relink(Graphics_Program* program)
{
    // Hot-reload reuses the same program id. Detach (and delete) any prior
    // shaders first — glDeleteShader while still attached only flags for
    // deletion; leaving them attached causes "duplicate definition of main".
    GLint attached_count = 0;
    glGetProgramiv(program->id, GL_ATTACHED_SHADERS, &attached_count);
    if (attached_count > 0)
    {
        GLuint attached[4];
        GLsizei n = 0;
        GLsizei to_get = attached_count > 4 ? 4 : (GLsizei)attached_count;
        glGetAttachedShaders(program->id, to_get, &n, attached);
        for (GLsizei i = 0; i < n; i++)
        {
            glDetachShader(program->id, attached[i]);
            glDeleteShader(attached[i]);
        }
    }

    // Clear hashamp cache:
    hashmap_clear(&program->uniforms);

    return graphics_program_compile(program);
}

b8 graphics_program_compile(Graphics_Program* program)
{
    if (program == NULL || program->shader == NULL || program->allocator == NULL)
    {
        return false;
    }

    u64 mark = program->allocator->pos;
    glUseProgram(program->id);

    Mint_File_Handle vertex_file = program->shader->vertex;
    if (!file_seek(vertex_file, 0, FILE_SEEK_BEGIN))
    {
        GRAPHICS_ERROR("Failed to seek vertex shader to begin");
        arena_popto(program->allocator, mark);
        return false;
    }

    u64 shader_file_size = file_size(vertex_file);
    char* vertex_code = arallocate_n(program->allocator, char, shader_file_size + 1, MINT_ALLOCATION_ZERO);
    if (vertex_code == NULL)
    {
        GRAPHICS_ERROR("Failed to allocate vertex shader source");
        arena_popto(program->allocator, mark);
        return false;
    }
    file_read(vertex_file, vertex_code, shader_file_size);
    vertex_code[shader_file_size] = '\0';

    GLuint vertex_shader = glCreateShader(GL_VERTEX_SHADER);
    const char* vc = vertex_code;
    GLint vertex_len = (GLint)shader_file_size;
    glShaderSource(vertex_shader, 1, &vc, &vertex_len);
    glCompileShader(vertex_shader);
    compile_errors(vertex_shader, "VERTEX");

    GLint vertex_ok = GL_FALSE;
    glGetShaderiv(vertex_shader, GL_COMPILE_STATUS, &vertex_ok);

    Mint_File_Handle fragment_file = program->shader->fragment;
    if (!file_seek(fragment_file, 0, FILE_SEEK_BEGIN))
    {
        GRAPHICS_ERROR("Failed to seek fragment shader to begin");
        glDeleteShader(vertex_shader);
        arena_popto(program->allocator, mark);
        return false;
    }

    shader_file_size = file_size(fragment_file);
    char* fragment_code = arallocate_n(program->allocator, char, shader_file_size + 1, MINT_ALLOCATION_ZERO);
    if (fragment_code == NULL)
    {
        GRAPHICS_ERROR("Failed to allocate fragment shader source");
        glDeleteShader(vertex_shader);
        arena_popto(program->allocator, mark);
        return false;
    }
    file_read(fragment_file, fragment_code, shader_file_size);
    fragment_code[shader_file_size] = '\0';

    GLuint fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);
    const char* fc = fragment_code;
    GLint fragment_len = (GLint)shader_file_size;
    glShaderSource(fragment_shader, 1, &fc, &fragment_len);
    glCompileShader(fragment_shader);
    compile_errors(fragment_shader, "FRAGMENT");

    GLint fragment_ok = GL_FALSE;
    glGetShaderiv(fragment_shader, GL_COMPILE_STATUS, &fragment_ok);

    glAttachShader(program->id, vertex_shader);
    glAttachShader(program->id, fragment_shader);
    glLinkProgram(program->id);
    compile_errors(program->id, "PROGRAM");
    compile_errors(program->id, "VALIDATE");

    GLint link_ok = GL_FALSE;
    glGetProgramiv(program->id, GL_LINK_STATUS, &link_ok);

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    arena_popto(program->allocator, mark);

    program->shader->dirty = false;
    return vertex_ok == GL_TRUE && fragment_ok == GL_TRUE && link_ok == GL_TRUE;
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
        uniform, (i64)location, (i64)data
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
        uniform, (i64)location, (f64)data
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
        (i64)location, (f64)data.x, (f64)data.y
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
