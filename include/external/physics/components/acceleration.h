#pragma once
#include"math/vec2.h"

typedef struct
{
    Vec2 acceleration;
} Acceleration_Component;

#define MINT_APPLY_ACCELERATION(entity, ...) \
    do { \
        Acceleration_Component* accel = MINT_COMPONENT(entity, Acceleration); \
        accel->acceleration = vec2_add(accel->acceleration, (Vec2){__VA_ARGS__}); \
    } while (0)
