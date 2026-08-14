#pragma once
#include"ECS/view.h"

typedef struct
{
    Mint_View view;
} Mint_Force_System;

Mint_Force_System mint_force_system_create();
void mint_force_system_apply(Mint_Force_System* system);

