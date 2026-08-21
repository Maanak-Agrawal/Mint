#pragma once
#include "ECS/view.h"

typedef struct
{
    Mint_View view;
} Collision_Resolution_System;

Collision_Resolution_System collision_resolution_system_create();
void collision_resolution_system_resolve(Collision_Resolution_System* system);
