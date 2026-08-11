#pragma once
#include"math/vec3.h"

// Different from raw-geometry because it only works in tangent with a transform component.
typedef struct
{
    i32 depth;
    Vec3 color;
} Rectangle_Drawable_Component;
