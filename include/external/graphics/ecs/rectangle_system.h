#pragma once
#include"ECS/view.h"

typedef struct
{
    Mint_View rectangles;
    Mint_View u_rectangles;
} Rectangle_Graphics_System; 

Rectangle_Graphics_System rectangle_system_create();
void rectangle_system_render(Rectangle_Graphics_System* system);

