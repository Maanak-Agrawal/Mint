#pragma once
#include"core/types.h"
#include"math/vec2.h"
#include"data_structures/array.h"

/*
 *  One rectangle instance for the instanced pipeline.
 *  depth → gl_Position.z; rotation is radians; color is opaque RGB.
 *  Serialized stride is 36 bytes (i32 + 2×Vec2 + f32[3] + f32).
 */
typedef struct
{
    i32 depth;
    Vec2 pos;
    Vec2 size;
    f32 color[3]; // should be a vec3. just want stuff on screen, gonna be lazy for a bit.
    f32 rotation; // radians
} Rectangle;

/*
 *  Construct a Rectangle value (copies the three color components).
 */
Rectangle rectangle_create(i32 depth, Vec2 pos, Vec2 size, f32 color[3], f32 rotation);

/*
 *  Append serialized instance bytes to the batch byte array (Batch.serializer).
 */
void rectangle_serialize(void* instance, Array* bytes);
