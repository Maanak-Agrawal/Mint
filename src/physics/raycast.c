#include"physics/raycast.h"
#include "math/constants.h"

Raycast_Result raycast_rect(Ray_Geometry ray, Rectangle_Geometry rect)
{
    Raycast_Result result = (Raycast_Result){0};

    Vec2 max = rect_bottomright(rect);

    f32 tmin = -INFINITY;
    f32 tmax = INFINITY;

    Vec2 normal = vec2(0, 0);

    // X axis intersection
    if (MINT_ABS(ray.direction.x) < MINT_EPSILON_F)
    {
        if (ray.origin.x < rect.pos.x || ray.origin.x > max.x)
        {
            return result;
        }
    }
    else
    {
        f32 tx1 = (rect.pos.x - ray.origin.x) / ray.direction.x;
        f32 tx2 = (max.x - ray.origin.x) / ray.direction.x;

        if (tx1 > tx2)
        {
            f32 temp = tx1;
            tx1 = tx2;
            tx2 = temp;
        }

        if (tx1 > tmin)
        {
            tmin = tx1;
            normal = (ray.direction.x > 0) ? vec2(-1, 0) : vec2(1, 0);
        }

        tmax = MINT_MIN(tmax, tx2);

        if (tmin > tmax)
        {
            return result;
        }
    }


    // Y axis intersection
    if (fabsf(ray.direction.y) < MINT_EPSILON_F)
    {
        if (ray.origin.y < rect.pos.y || ray.origin.y > max.y)
        {
            return result;
        }
    }
    else
    {
        f32 ty1 = (rect.pos.y - ray.origin.y) / ray.direction.y;
        f32 ty2 = (max.y - ray.origin.y) / ray.direction.y;

        if (ty1 > ty2)
        {
            f32 temp = ty1;
            ty1 = ty2;
            ty2 = temp;
        }

        if (ty1 > tmin)
        {
            tmin = ty1;
            normal = (ray.direction.y > 0) ? vec2(0, -1) : vec2(0, 1);
        }

        tmax = MINT_MIN(tmax, ty2);

        if (tmin > tmax)
        {
            return result;
        }
    }


    if (tmax < 0)
    {
        return result;
    }

    result.hit = true;

    // If ray starts inside the Rectangle_Geometry, tmin will be negative.
    result.distance = (tmin >= 0) ? tmin : tmax;

    result.point = vec2_add(ray.origin, vec2_scale(ray.direction, result.distance));

    result.normal = normal;

    return result;
}