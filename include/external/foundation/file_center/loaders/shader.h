#pragma once
#include"data_structures/string.h"

typedef struct
{
    const char* vertex_path;
    const char* fragment_path;
} Shader_Load_Ctx;

String_View* fc_shader_cache_key(const char* vertex_path, const char* fragment_path);
void* fc_make_shader(String_View* key, void* user);
void fc_shader_destroy(void* ptr);
