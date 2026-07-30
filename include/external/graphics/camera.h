#pragma once
#include"math/vec2.h"

typedef struct
{
    Vec2 pos;
    f32 zoom;
} Camera;

Camera camera_create(Vec2 pos, f32 zoom);