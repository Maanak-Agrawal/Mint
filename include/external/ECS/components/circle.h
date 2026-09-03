#pragma once
#include"math/vec2.h"

// Different from raw-geometry because it only works in tangent with a transform component.
// Engine code assumes that: transform.pos + circle.offset = circles's center
typedef struct
{
    Vec2 offset;
    f32 radius;
} Circle_Component;

#define CIRCLE_COMPONENT_CALC_OFFSET(size) ( vec2(0.0f, 0.0f) )
