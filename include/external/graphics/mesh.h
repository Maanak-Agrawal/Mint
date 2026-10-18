#pragma once
#include"core/types.h"
#include "platform/file.h"

typedef struct
{
    Mint_File_Handle source;
    b8 dirty;
    const f32* vertices;
    const u32* vertex_indices;
    u32 vertex_count;
    u32 index_count;
} Mesh;

static const Mesh shape2D_mesh = (Mesh){
    .source = (Mint_File_Handle){.valid=false},
    .dirty = false,
    .vertices = (f32[]){
        -0.5,   -0.5,
        0.5,    -0.5,
        0.5,    0.5,
        -0.5,   0.5,
    },
    .vertex_indices = (u32[]){
        0, 1, 2,
        2, 3, 0
    },
    .vertex_count = 4,
    .index_count = 6,
};
