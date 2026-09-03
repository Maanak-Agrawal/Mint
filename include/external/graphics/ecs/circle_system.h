#pragma once
#include"ECS/view.h"

typedef struct
{
    Mint_View circles;
    Mint_View u_circles;
} Circle_Graphics_System; 

Circle_Graphics_System circle_system_create();
void circle_system_render(Circle_Graphics_System* system);
