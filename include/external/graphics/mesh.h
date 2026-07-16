#pragma once
#include"core/types.h"
#include "platform/file.h"

static const f32 rectangle_mesh[] =
{
    -0.5,   -0.5,
    0.5,    -0.5,
    0.5,    0.5,
    -0.5,   0.5,
};
static const u32 rectangle_mesh_indices[] =
{
    0, 1, 2,
    2, 3, 0
};
static const u8 rectangle_vertex_count = 6;

typedef struct
{
    Mint_File_Handle source;
    b8 dirty;
    const f32* vertices;
    const u32* vertex_indices;
    u32 vertex_count;
    u32 index_count;
} Mesh;

