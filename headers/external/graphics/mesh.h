#pragma once
#include"core/types.h"
#include"core/math/vec2.h"

static const f32 rectangle_mesh[] =
{
    -0.5,   -0.5,
    0.5,    -0.5,
    0.5,    0.5,

//    0.5,    0.5,
    -0.5,   0.5,
//  -0.5,  -0.5
};
static const u32 rectangle_mesh_indices[] =
{
    0, 1, 2,
    2, 3, 0
};
static const u8 rectangle_vertex_count = 6;
