#pragma once
#include"math/geometry/rectangle.h"
#include"math/geometry/circle.h"

typedef struct
{
    b8 hit;
    Vec2 normal;
    f32 depth;
} Collision_Result;


#define col_rr(r1, r2) (collision_rect_rect((r1), (r2)))
Collision_Result collision_rect_rect(Rectangle r1, Rectangle r2);

#define col_rc(r, c) (collision_rect_circle((r), (c)))
Collision_Result collision_rect_circle(Rectangle r, Circle c);

#define col_cc(c1, c2) (collision_circle_circle((c1), (c2)))
Collision_Result collision_circle_circle(Circle cf, Circle c2);