#include"graphics/graphics.h"
#include"platform/file.h"
#include"core/window.h"
#include"core/memory_context.h"
#include"math/mat3.h"
#include"math/vec2.h"
#include"graphics/log.h"
#include"graphics/pipeline/rectangle/pipeline.h"
#include<glad/glad.h>

typedef struct 
{
    b8 valid;
    u32 win_height;
    u32 win_width;

    // Here while we wait on a proper camera abstraction
    Vec2 cam_pos;

    Mat3 projection_mat;
    Rectangle_Pipeline rectangle_pipeline;
} Graphics;

static Graphics graphics;

void mint_graphics_init()
{
    graphics = (Graphics){0};
    if (!gladLoadGL())
    {
        return;
    }
    graphics.valid = true;

    mint_window_get_size(&graphics.win_width, &graphics.win_width);
    graphics.projection_mat = mat3_from_values(
        2.0f / (f32)graphics.win_width,   0.0f,                                0.0f,
        0.0f,                            2.0f / (f32)graphics.win_height,      0.0f,
       -1.0f,                            -1.0f,                               1.0f
    );


    // move the accessors to config files later on
    // move all file ownership to centralized and normalized location
    Mint_File_Handle rectangle_vertex_shader = file_open("src/graphics/pipeline/rectangle/rectangle.vert", FILE_READ);
    Mint_File_Handle rectangle_fragment_shader = file_open("src/graphics/pipeline/rectangle/rectangle.frag", FILE_READ);
    graphics.rectangle_pipeline = rectangle_pipeline_create(graphics.projection_mat, &rectangle_vertex_shader, &rectangle_fragment_shader, memory_context.persistent_heap);
    file_close(&rectangle_vertex_shader);
    file_close(&rectangle_vertex_shader);

    mint_logger_register_channel(mint_log_default(), MINT_LOG_GRAPHICS, MINT_LOG_INFO);
    ENGINE_INFO("Initialized Mint Graphics with Rendering pipeline (default shaders)");
}

void mint_graphics_shutdown()
{
    if (!graphics.valid)
    {
        return;
    }
    rectangle_pipeline_destroy(&graphics.rectangle_pipeline);
    graphics = (Graphics){0};
    ENGINE_INFO("Shutdown Mint Graphics");
}

void mint_draw_rectangle_u(Rectangle instance, Rectangle_Uniform uniform)
{
    rectangle_pipeline_add(&graphics.rectangle_pipeline, instance, uniform);
}

void mint_render()
{
    GRAPHICS_TRACE("Beginning frame render...");
    glClearColor(0.08f, 0.08f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    rectangle_pipeline_render(&graphics.rectangle_pipeline);

    mint_window_swap_buffers();
    GRAPHICS_TRACE("Frame Rendered!");
}

