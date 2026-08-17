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
Collision_Result collision_rect_rect(Rectangle_Geometry r1, Rectangle_Geometry r2);

#define col_rc(r, c) (collision_rect_circle((r), (c)))
Collision_Result collision_rect_circle(Rectangle_Geometry r, Circle_Geometry c);

#define col_cc(c1, c2) (collision_circle_circle((c1), (c2)))
Collision_Result collision_circle_circle(Circle_Geometry cf, Circle_Geometry c2);

#define colr_resolve(result, r) (collision_resolve_rect((result), (r)))
void collision_resolve_rect(Collision_Result result, Rectangle_Geometry* r);

#define colc_resolve(result, c) (collision_resolve_rect((result), (c)))
void collision_resolve_circle(Collision_Result result, Circle_Geometry* c);

typedef Collision_Result (*Collision_Function)(void*, void*);
static Collision_Result collision_rect_rect_generic(void* a, void* b)
{
    Rectangle_Geometry* r1 = a;
    Rectangle_Geometry* r2 = b;
    return collision_rect_rect(*r1, *r2);
}

static Collision_Result collision_rect_circle_generic(void* a, void* b)
{
    Rectangle_Geometry* r = a;
    Circle_Geometry* c = b;
    return collision_rect_circle(*r, *c);
}

static Collision_Result collision_circle_rect_generic(void* a, void* b)
{
    Circle_Geometry* c = a;
    Rectangle_Geometry* r = b;
    Collision_Result result = collision_rect_circle(*r, *c);
    result.normal = vec2_scale(result.normal, -1);
    return result;
}

static Collision_Result collision_circle_circle_generic(void* a, void* b)
{
    Circle_Geometry* c1 = a;
    Circle_Geometry* c2 = b;
    return collision_circle_circle(*c1, *c2);
}
