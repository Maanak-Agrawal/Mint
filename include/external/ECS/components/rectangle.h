#pragma once
#include"math/vec2.h"

// Different from raw-geometry because it only works in tangent with a transform component.
// Engine code assumes that: transform.pos + rectangle.offset = rectangle's top-left corner
typedef struct
{
    Vec2 offset;
    Vec2 size;
} Rectangle_Component;

#define RECTANGLE_COMPONENT_CALC_OFFSET(size) ( vec2(-size.x * 0.5f, -size.y * 0.5f) )