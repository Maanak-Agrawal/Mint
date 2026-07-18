#pragma once
#include"core/types.h"
#include"math/vec2.h"

/*
 *  Mat3 stores 9 floats in OpenGL column-major order in `data[]`:
 *    data[0..2] = column 0, data[3..5] = column 1, data[6..8] = column 2
 *  Upload with glUniformMatrix3fv(..., GL_FALSE, data).
 *  mat3_from_values(a,b,c, d,e,f, g,h,i) packs in that call order (column-major).
 */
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

/* Ortho map [0,w]×[0,h] → NDC, column-major for GL_FALSE upload. */
static inline Mat3 mat3_ortho(f32 width, f32 height)
{
    return mat3_from_values(
        2.0f / width, 0.0f,          0.0f,
        0.0f,         2.0f / height, 0.0f,
       -1.0f,        -1.0f,          1.0f
    );
}


