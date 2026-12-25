#pragma once
#include"data_structures/array.h"
#include"data_structures/string.h"

typedef struct
{
    const char* vertex_path;
    const char* fragment_path;
    Array* search_directories; /* shader_paths roots; may be NULL */
} Shader_Load_Ctx;

String_View* fc_shader_cache_key(const char* vertex_path, const char* fragment_path);
void* fc_make_shader(String_View* key, void* user);
void fc_shader_destroy(void* ptr, b8 retain_pointer, b8 retain_resources);
