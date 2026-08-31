#include"physics/collision.h"
#include"math/constants.h"
#include "math/geometry/rectangle.h"
#include "math/vec2.h"
#include "core/logger.h"
#include "input/input.h"

Collision_Result collision_rect_rect(Rectangle_Geometry r1, Rectangle_Geometry r2)
{
    Collision_Result result = (Collision_Result){0};
    Vec2 r1_br = rect_bottomright(r1);
    Vec2 r2_br = rect_bottomright(r2);

    f32 left = MINT_MAX(r1.pos.x, r2.pos.x);
    f32 right = MINT_MIN(r1_br.x, r2_br.x);
    f32 top = MINT_MAX(r1.pos.y, r2.pos.y);
    f32 bottom = MINT_MIN(r1_br.y, r2_br.y);

    Vec2 overlap = vec2(right - left, bottom - top);

if (input_key_down(MK_P))
{
ENGINE_DEBUG(
    "RR: r1=(%v2) size=(%v2) br=(%v2)",
    r1.pos,
    r1.size,
    r1_br
);

ENGINE_DEBUG(
    "RR: r2=(%v2) size=(%v2) br=(%v2)",
    r2.pos,
    r2.size,
    r2_br
);

ENGINE_DEBUG(
    "RR: left=%f right=%f overlap.x=%f top=%f bottom=%f overlap.y=%f",
    left, right, overlap.x,
    top, bottom, overlap.y
);
}

    if (overlap.x <= 0 || overlap.y <= 0)
    {
        return result;
    }

    result.hit = true;
    Vec2 r1_center = rect_center(r1);
    Vec2 r2_center = rect_center(r2);
    if (overlap.x < overlap.y)
    {
        result.depth = overlap.x;
        result.normal = (r1_center.x < r2_center.x) ? vec2(-1, 0) : vec2(1, 0);
    }
    else
    {
        result.depth = overlap.y;
        result.normal = (r1_center.y < r2_center.y) ? vec2(0, -1) : vec2(0, 1);
    }

    return result;
}

Collision_Result collision_rect_circle(Rectangle_Geometry r, Circle_Geometry c)
{
    Collision_Result result = (Collision_Result){0};
    Vec2 r_br = rect_bottomright(r);
    Vec2 closest = vec2(
        MINT_CLAMP(c.center.x, r.pos.x, r_br.x),
        MINT_CLAMP(c.center.y, r.pos.y, r_br.y)
    );
    Vec2 delta = vec2_sub(c.center, closest);
    f32 dist_sq = vec2_lensq(delta);
    if (dist_sq > c.radius * c.radius)
    {
        return result;
    }
    result.hit = true;
    f32 dist = sqrtf(dist_sq);
    if (dist > MINT_EPSILON_F)
    {
        result.normal = vec2(delta.x / dist, delta.y / dist);
        result.depth = c.radius - dist;
    }
    else
    {
        // Circle center lies inside the Rectangle_Geometry.
        f32 left   = c.center.x - r.pos.x;
        f32 right  = r_br.x - c.center.x;
        f32 top    = c.center.y - r.pos.y;
        f32 bottom = r_br.y - c.center.y;

        result.depth = left;
        result.normal = vec2(-1, 0);
        if (right < result.depth)
        {
            result.depth = right;
            result.normal = vec2(1, 0);
        }
        if (top < result.depth)
        {
            result.depth = top;
            result.normal = vec2(0, -1);
        }
        if (bottom < result.depth)
        {
            result.depth = bottom;
            result.normal = vec2(0, 1);
        }
        result.depth += c.radius;
    }

    return result;
}

Collision_Result collision_circle_circle(Circle_Geometry c1, Circle_Geometry c2)
{
    Collision_Result result = (Collision_Result){0};
    Vec2 delta = vec2_sub(c2.center, c1.center);
    f32 dist_sq = vec2_lensq(delta);
    f32 radius_sum = c1.radius + c2.radius;
    if (dist_sq > radius_sum * radius_sum)
    {
        return result;
    }
    result.hit = true;
    f32 dist = sqrtf(dist_sq);
    if (dist > MINT_EPSILON_F)
    {
        result.normal = vec2(delta.x / dist, delta.y / dist);
        result.depth = radius_sum - dist;
    }
    else
    {
        // Same center; choose an arbitrary direction.
        result.normal = vec2(1, 0);
        result.depth = radius_sum;
    }

    return result;
}

void collision_resolve_rect(Collision_Result result, Rectangle_Geometry* r)
{
    r->pos = vec2_add(r->pos, vec2_scale(result.normal, result.depth));
}

void collision_resolve_circle(Collision_Result result, Circle_Geometry* c)
{
    c->center = vec2_add(c->center, vec2_scale(result.normal, result.depth));
}