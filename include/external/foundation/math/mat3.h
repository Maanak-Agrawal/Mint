#pragma once
#include"core/types.h"
#include"math/vec2.h"

typedef struct
{
    f32 data[9];
} Mat3;

static inline Mat3 mat3_from_values(f32 a, f32 b, f32 c, f32 d, f32 e, f32 f, f32 g, f32 h, f32 i)
{
    return (Mat3){ a, b, c, d, e, f, g, h, i };
}

static inline Mat3 mat3_identity()
{
    return mat3_from_values(
        1.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 1.0f
    );
}


