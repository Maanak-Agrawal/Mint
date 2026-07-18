#pragma once
#include"core/types.h"
#include"math/vec2.h"

/*
 *  3×3 matrix of f32 in OpenGL column-major order in `data[]`:
 *    data[0..2] = column 0, data[3..5] = column 1, data[6..8] = column 2
 *  Upload with glUniformMatrix3fv(..., GL_FALSE, m.data).
 *  Intended for 2D affine / projection transforms (column-vector multiply in GLSL).
 */
typedef struct
{
    f32 data[9];
} Mat3;

/*
 *  Pack nine scalars into data[0..8] in call order (column-major).
 *  mat3_from_values(a,b,c, d,e,f, g,h,i) → columns (a,b,c), (d,e,f), (g,h,i).
 */
static inline Mat3 mat3_from_values(f32 a, f32 b, f32 c, f32 d, f32 e, f32 f, f32 g, f32 h, f32 i)
{
    return (Mat3){ a, b, c, d, e, f, g, h, i };
}

/*
 *  Identity matrix (1s on diagonal). Layout-agnostic.
 */
static inline Mat3 mat3_identity()
{
    return mat3_from_values(
        1.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 1.0f
    );
}

/*
 *  Orthographic projection: world [0,width]×[0,height] → NDC [-1,1]².
 *  Column-major packing for GL_FALSE upload. Does not guard width/height == 0
 *  (division yields Inf / NaN — callers must validate).
 *
 *  GLSL mat3 * vec3 maps:
 *    x' = 2x/width  - 1
 *    y' = 2y/height - 1
 */
static inline Mat3 mat3_ortho(f32 width, f32 height)
{
    return mat3_from_values(
        2.0f / width, 0.0f,          0.0f,
        0.0f,         2.0f / height, 0.0f,
       -1.0f,        -1.0f,          1.0f
    );
}
