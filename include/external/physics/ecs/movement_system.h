#pragma once
#include"ECS/view.h"

typedef struct
{
    Mint_View view;
} Mint_Movement_System;

Mint_Movement_System mint_movement_system_create();
void mint_movement_system_apply(Mint_Movement_System* system);


