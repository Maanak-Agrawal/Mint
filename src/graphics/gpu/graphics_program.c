#include"graphics/gpu/graphics_program.h"
#include "core/logger.h"
#include "data_structures/string.h"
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
        GRAPHICS_ASSERT(status != GL_FALSE, "Program (%u) link failed\nLog: %sv", (u64)id, string_view_from_cstr(info_log));
        GRAPHICS_TRACE("Program (%u) linked successfully", (u64)id);
    }
    else if (strcmp(type, "VALIDATE") == 0)
    {
        glValidateProgram(id);
        glGetProgramiv(id, GL_VALIDATE_STATUS, &status);
        glGetProgramInfoLog(id, sizeof(info_log), NULL, info_log);
        GRAPHICS_ASSERT(status != GL_FALSE, "Program (%u) validation failed\nLog:%sv", (u64)id, string_view_from_cstr(info_log));
        GRAPHICS_TRACE("Program (%u) validated successfully", (u64)id);
    }
    else
    {
        glGetShaderiv(id, GL_COMPILE_STATUS, &status);
        glGetShaderInfoLog(id, sizeof(info_log), NULL, info_log);
        GRAPHICS_ASSERT(status != GL_FALSE, "%c Shader (%u) compilation failed\nLog:%sv", type, (u64)id, string_view_from_cstr(info_log));
        GRAPHICS_TRACE("%c Shader (%u) compiled successfully", type, (u64)id);

    }
}

Graphics_Program graphics_program_create(Arena* allocator, Shader* shader)
{
    Graphics_Program program = (Graphics_Program){
        .shader = shader,
        .allocator = allocator,
        .uniforms = hmap_create(char*, GLint, Hashmap_Owned, hashcstr, equalscstr)
    };

    program.id = glCreateProgram();

    GRAPHICS_TRACE("Creating graphics program %u", (u64)program.id);

    return program;
}

void graphics_program_destroy(Graphics_Program* program)
{
    if (program == NULL)
    {
        GRAPHICS_WARNING("attempted to destroy a NULL graphics program");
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

void graphics_program_relink(Graphics_Program* program)
{
    GRAPHICS_ASSERT(program != NULL, "cannot relink a NULL graphics program.");
    GRAPHICS_ASSERT(program->shader != NULL, "cannot relink a graphics program with a NULL shader.");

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
    graphics_program_compile(program);
}

void graphics_program_compile(Graphics_Program* program)
{
    GRAPHICS_ASSERT(program != NULL, "cannot compile a NULL graphics program.");
    GRAPHICS_ASSERT(program->shader != NULL, "cannot compile a graphics program with a NULL shader.");
    GRAPHICS_ASSERT(program->allocator != NULL, "cannot compile a graphics program with a NULL allocator.");

    u64 mark = program->allocator->pos;

    // make sure the vertex file is accessible
    Mint_File_Handle vertex_file = *program->shader->vertex;
    GRAPHICS_ASSERT(vertex_file.valid, "Invalid vertex shader file %u", vertex_file);
    GRAPHICS_ASSERT(file_seek(vertex_file, 0, FILE_SEEK_BEGIN), "Failed to seek vertex shader (file %u) to beginning", vertex_file);

    // load in vertex source code
    u64 shader_file_size = file_size(vertex_file);
    char* vertex_code = arallocate_n(program->allocator, char, shader_file_size + 1, MINT_ALLOCATION_ZERO);
    GRAPHICS_ASSERT(vertex_code != NULL, "Failed to allocate memory for vertex shader source, arena=%p size=%u", program->allocator, shader_file_size + 1);
    file_read(vertex_file, vertex_code, shader_file_size);
    vertex_code[shader_file_size] = '\0';

    // compile vertex code
    GLuint vertex_shader = glCreateShader(GL_VERTEX_SHADER);
    const char* vc = vertex_code;
    GLint vertex_len = (GLint)shader_file_size;
    glShaderSource(vertex_shader, 1, &vc, &vertex_len);
    glCompileShader(vertex_shader);
    compile_errors(vertex_shader, "VERTEX");

    // make sure the fragment file is accessible
    Mint_File_Handle fragment_file = *program->shader->fragment;
    GRAPHICS_ASSERT(fragment_file.valid, "Invalid fragment shader file %u", fragment_file);
    GRAPHICS_ASSERT(file_seek(fragment_file, 0, FILE_SEEK_BEGIN), "Failed to seek fragment shader (file %u) to beginning", fragment_file);

    // load in fragment source code
    shader_file_size = file_size(fragment_file);
    char* fragment_code = arallocate_n(program->allocator, char, shader_file_size + 1, MINT_ALLOCATION_ZERO);
    GRAPHICS_ASSERT(fragment_code != NULL, "Failed to allocate fragment shader source");
    file_read(fragment_file, fragment_code, shader_file_size);
    fragment_code[shader_file_size] = '\0';

    // compile fragment code
    GLuint fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);
    const char* fc = fragment_code;
    GLint fragment_len = (GLint)shader_file_size;
    glShaderSource(fragment_shader, 1, &fc, &fragment_len);
    glCompileShader(fragment_shader);
    compile_errors(fragment_shader, "FRAGMENT");

    // hook everything up and make sure everything works.
    glAttachShader(program->id, vertex_shader);
    glAttachShader(program->id, fragment_shader);
    glLinkProgram(program->id);
    compile_errors(program->id, "PROGRAM");
    compile_errors(program->id, "VALIDATE");

    // clean up
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    arena_popto(program->allocator, mark);
    program->shader->dirty = false;

    GRAPHICS_DEBUG("Vertex: %c", vertex_code);
    GRAPHICS_DEBUG("Fragment: %c", fragment_code);

    GRAPHICS_TRACE("Graphics program %u compiled and linked successfully", (u64)program->id);
}

void graphics_program_bind(Graphics_Program* program)
{
    GRAPHICS_ASSERT(program != NULL, "cannot bind a NULL graphics program");
    glUseProgram(program->id);
    GRAPHICS_TRACE("Bound graphics program %u", (u64)program->id);
}

void graphics_program_unbind()
{
    glUseProgram(0);
    GRAPHICS_TRACE("Unbound graphics program");
}

GLint graphics_program_find_uniform(Graphics_Program* program, char* uniform)
{
    GLint* value = (GLint*)(hashmap_get(&program->uniforms, uniform));
    if (value != NULL)
    {
        return *value;
    }
    else
    {
        GLint uniform_id = glGetUniformLocation(program->id, uniform);
        hashmap_put(&program->uniforms, uniform, &uniform_id, NULL);
        return uniform_id;
    }

}

void graphics_program_set_uniformi(Graphics_Program* program, char* uniform, i32 data)
{
    GRAPHICS_ASSERT(program != NULL, "cannot find uniform in a NULL graphics program");
    GRAPHICS_ASSERT(uniform != NULL, "cannot find a NULL uniform in graphics program %u", (u64)program->id);

    GLint location = graphics_program_find_uniform(program, uniform);
    GRAPHICS_TRACE(
        "Set uniform %c location=%i type=i32 value=%i",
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
    GRAPHICS_ASSERT(program != NULL, "cannot find uniform in a NULL graphics program");
    GRAPHICS_ASSERT(uniform != NULL, "cannot find a NULL uniform in graphics program %u", (u64)program->id);

    GLint location = graphics_program_find_uniform(program, uniform);
    GRAPHICS_TRACE(
        "Set uniform %c location=%i type=f32 value=%f",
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
    GRAPHICS_ASSERT(program != NULL, "cannot find uniform in a NULL graphics program");
    GRAPHICS_ASSERT(uniform != NULL, "cannot find a NULL uniform in graphics program %u", (u64)program->id);

    GLint location = graphics_program_find_uniform(program, uniform);
    GRAPHICS_TRACE("Set uniform %c location=%i type=vec2 value=%v2", uniform, (i64)location, data);
    if (location == -1)
    {
        GRAPHICS_WARNING("Warning: uniform %c location is -1", uniform);
    }

    glUniform2f(location, data.x, data.y);
}

void graphics_program_set_uniform_mat3(Graphics_Program* program, char* uniform, Mat3 data)
{
    GRAPHICS_ASSERT(program != NULL, "cannot find uniform in a NULL graphics program");
    GRAPHICS_ASSERT(uniform != NULL, "cannot find a NULL uniform in graphics program %u", (u64)program->id);

    GLint location = graphics_program_find_uniform(program, uniform);
    GRAPHICS_TRACE(
        "Set uniform %c location=%i type=mat3 value=[%f, %f, %f, %f, %f, %f, %f, %f, %f]", uniform, (i64)location,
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
