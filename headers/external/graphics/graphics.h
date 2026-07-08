#pragma once
#include"pipeline/rectangle/uniform.h"
#include"pipeline/rectangle/instance.h"

#define mint_draw_rectangle(rectangle) (mint_draw_rectangle_u((rectangle), (Rectangle_Uniform){0}))
void mint_graphics_init();
void mint_graphics_shutdown();
void mint_draw_rectangle_u(Rectangle instance, Rectangle_Uniform uniform);
void mint_render();

