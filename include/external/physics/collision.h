#pragma once
#include"math/geometry/rectangle.h"
#include"math/geometry/circle.h"

typedef struct
{
    b8 hit;
    Vec2 normal;
    f32 depth;
} Collision_Result;


// Normals will define how to move first shape out of second shape. (a -> b)

#define col_rr(r1, r2) (collision_rect_rect((r1), (r2)))
Collision_Result collision_rect_rect(Rectangle_Geometry r1, Rectangle_Geometry r2);

#define col_rc(r, c) (collision_rect_circle((r), (c)))
// The normal states how to move the rectangle out of the circle. (a -> b)
Collision_Result collision_rect_circle(Rectangle_Geometry r, Circle_Geometry c);

#define col_cc(c1, c2) (collision_circle_circle((c1), (c2)))
Collision_Result collision_circle_circle(Circle_Geometry cf, Circle_Geometry c2);

#define colr_resolve(result, r) (collision_resolve_rect((result), (r)))
void collision_resolve_rect(Collision_Result result, Rectangle_Geometry* r);

#define colc_resolve(result, c) (collision_resolve_circle((result), (c)))
void collision_resolve_circle(Collision_Result result, Circle_Geometry* c);