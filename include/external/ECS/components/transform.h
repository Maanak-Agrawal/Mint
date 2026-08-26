#pragma once
#include"math/vec2.h"

// Pos does not represent anything but world-space point (i think of it as an origin, or anchor point).
typedef struct
{
    Vec2 pos;
    f32 rotation;
} Transform_Component;
