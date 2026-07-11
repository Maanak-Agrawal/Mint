#pragma once
#include<glad/glad.h>
#include"core/types.h"

typedef struct
{
    GLuint id;
    u32 count;
} EBO;

EBO ebo_create(const void* data, u32 size, u32 usage);
void ebo_destroy(EBO* ebo);
void ebo_bind(EBO* ebo);
void ebo_unbind();

