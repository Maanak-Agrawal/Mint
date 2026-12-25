#pragma once
#include "graphics/camera.h"
#include "graphics/pipeline/line/instance.h"
#include "graphics/pipeline/line/uniform.h"
#include"pipeline/shape/uniform.h"
#include"pipeline/shape/instance.h"
#include"pipeline/line/uniform.h"
#include"pipeline/line/instance.h"

#define mint_draw_rectangle(rectangle) (mint_draw_rectangle_u((rectangle), (Rectangle_Uniform){0}))
#define mint_draw_outlined_rectangle(rectangle, thickness) (mint_draw_outlined_rectangle_u((rectangle), (thickness), (Line_Uniform){0}))
#define mint_draw_circle(circle) (mint_draw_circle_u((circle), (Circle_Uniform){0}))
#define mint_draw_outlined_circle(circle, thickness) (mint_draw_outlined_circle_u((circle), (thickness), (Line_Uniform){0}))
#define mint_draw_line(line) (mint_draw_line_u((line), (Line_Uniform){0}))
#define mint_draw_arrow(line) (mint_draw_arrow_u(line, (Line_Uniform){0}))

/*
 *  Load GLAD, build orthographic projection from the current window size,
 *  load rectangle shaders via File Center, and create the rectangle pipeline.
 *  Requires an active GL context (mint_window_init). On failure, module stays
 *  invalid and draw/render/shutdown no-op.
 */
void mint_graphics_init(const char* config_path);

/*
 *  Destroy the rectangle pipeline and clear module state. No-op if not valid.
 *  Does not free File Center–owned Shader assets.
 */
void mint_graphics_shutdown();

/*
 *  Reloads the config file settings
 *  As of currently; only communicates logger updates to logger.
 */
void mint_graphics_hotswap();

/*
 *  Queue one rectangle instance into the batch keyed by uniform.
 *  Drawn on the next mint_render(); batches do not persist across frames.
 */
void mint_draw_rectangle_u(Rectangle_Render instance, Rectangle_Uniform uniform);
void mint_draw_outlined_rectangle_u(Rectangle_Render rect, f32 thickness, Line_Uniform uniform);

void mint_draw_circle_u(Circle_Render instance, Circle_Uniform uniform);
void mint_draw_outlined_circle_u(Circle_Render circle, f32 thickness, Line_Uniform uniform);

void mint_draw_line_u(Line_Render instance, Line_Uniform uniform);
void mint_draw_arrow_u(Line_Render line, Line_Uniform uniform);

/*
 *  Clear the color buffer, render queued rectangles, and swap buffers.
 *  Rebuilds projection and glViewport if the framebuffer size changed.
 *  No-op if graphics is not valid.
 */
void mint_render();


Camera* mint_get_camera();
