#pragma once
#include"math/geometry/rectangle.h"
#include"math/geometry/circle.h"
#include"math/geometry/ray.h"

typedef struct
{
    b8 hit;
    Vec2 point;
    Vec2 normal;
    f32 distance;
} Raycast_Result;


#define ray_rr(ray, rect) (raycast_ray_rect((ray), (rect)))
Raycast_Result raycast_rect(Ray ray, Rectangle rect);

#define ray_rc(ray, circle) (raycast_ray_circle((ray), (circle)))
Raycast_Result raycast_circle(Ray ray, Circle circle);
