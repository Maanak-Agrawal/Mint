#pragma once
#include"pipeline/rectangle/uniform.h"
#include"pipeline/rectangle/instance.h"

/*
 *  Queue a rectangle with a zero-initialized Rectangle_Uniform (single default batch).
 */
#define mint_draw_rectangle(rectangle) (mint_draw_rectangle_u((rectangle), (Rectangle_Uniform){0}))

/*
 *  Load GLAD, build orthographic projection from the current window size,
 *  load rectangle shaders via File Center, and create the rectangle pipeline.
 *  Requires an active GL context (mint_window_init). On failure, module stays
 *  invalid and draw/render/shutdown no-op.
 */
void mint_graphics_init();

/*
 *  Destroy the rectangle pipeline and clear module state. No-op if not valid.
 *  Does not free File Center–owned Shader assets.
 */
void mint_graphics_shutdown();

/*
 *  Queue one rectangle instance into the batch keyed by uniform.
 *  Drawn on the next mint_render(); batches do not persist across frames.
 */
void mint_draw_rectangle_u(Rectangle instance, Rectangle_Uniform uniform);

/*
 *  Clear the color buffer, render queued rectangles, and swap buffers.
 *  Rebuilds projection and glViewport if the framebuffer size changed.
 *  No-op if graphics is not valid.
 */
void mint_render();
