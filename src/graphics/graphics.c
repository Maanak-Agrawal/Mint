#include"graphics/graphics.h"
#include "graphics/pipeline/line/instance.h"
#include "graphics/pipeline/line/pipeline.h"
#include "graphics/pipeline/shape/instance.h"
#include"window/window.h"
#include"core/memory_context.h"
#include "data_structures/string.h"
#include"file_center/hotswap/hotswap.h"
#include"file_center/file_center.h"
#include"math/constants.h"
#include"math/mat3.h"
#include"math/vec2.h"
#include"graphics/log.h"
#include"graphics/pipeline/shape/pipeline.h"
#include<glad/glad.h>

typedef struct 
{
    b8 valid;
    u32 win_height;
    u32 win_width;

    // Here while we wait on a proper camera abstraction
    Vec2 cam_pos;
    f32 cam_zoom;

    Mat3 projection_mat;
    Shape2D_Pipeline rectangle_pipeline;
    Shape2D_Pipeline circle_pipeline;
    Line_Pipeline line_pipeline;
} Graphics;

static Graphics graphics;

void mint_graphics_init()
{
    mint_logger_register_channel(mint_log_default(), MINT_LOG_GRAPHICS, MINT_LOG_INFO);
    graphics = (Graphics){0};
    if (!gladLoadGL())
    {
        GRAPHICS_ERROR("Failed to load OpenGL via GLAD");
        return;
    }
    graphics.cam_zoom = 1.0f;
    graphics.cam_pos = (Vec2){0.0f, 0.0f};

    Vec2 window_size = mint_window_get_fbsize(mint_window_main());
    graphics.win_width = (u32)window_size.x;
    graphics.win_height = (u32)window_size.y;
    if (graphics.win_width == 0 || graphics.win_height == 0)
    {
        GRAPHICS_ERROR("Invalid window size %ux%u", graphics.win_width, graphics.win_height);
        return;
    }

    glViewport(0, 0, (GLsizei)graphics.win_width, (GLsizei)graphics.win_height);
    graphics.projection_mat = mat3_ortho((f32)graphics.win_width, (f32)graphics.win_height);


    String_View shape2D_vertex_path = string_view_from_cstr("shape/shape2D.vert");
    String_View rectangle_fragment_path = string_view_from_cstr("shape/rectangle.frag");

    Shader* rectangle_shader = shader_load(shape2D_vertex_path.chars, rectangle_fragment_path.chars);

    if (rectangle_shader == NULL)
    {
        GRAPHICS_ERROR("Failed to load rectangle shaders");
        return;
    }
    hotswap_register_shader(&shape2D_vertex_path, &rectangle_fragment_path);
    graphics.rectangle_pipeline = shape2D_pipeline_create(graphics.projection_mat, rectangle_shader, memory_context.persistent_heap);

    if (graphics.rectangle_pipeline.heap == NULL)
    {
        GRAPHICS_ERROR("Failed to create rectangle pipeline");
        return;
    }

    String_View circle_fragment_path = string_view_from_cstr("shape/circle.frag");

    Shader* circle_shader = shader_load(shape2D_vertex_path.chars, circle_fragment_path.chars);

    if (circle_shader == NULL)
    {
        GRAPHICS_ERROR("Failed to load rectangle shaders");
        return;
    }
    hotswap_register_shader(&shape2D_vertex_path, &circle_fragment_path);
    graphics.circle_pipeline = shape2D_pipeline_create(graphics.projection_mat, circle_shader, memory_context.persistent_heap);

    if (graphics.circle_pipeline.heap == NULL)
    {
        GRAPHICS_ERROR("Failed to create rectangle pipeline");
        return;
    }
    
    String_View line_vertex_path = string_view_from_cstr("line/line.vert");
    String_View line_fragment_path = string_view_from_cstr("line/line.frag");
    Shader* line_shader = shader_load(line_vertex_path.chars, line_fragment_path.chars);
    if (line_shader == NULL)
    {
        GRAPHICS_ERROR("Failed to load line shaders");
        return;
    }
    hotswap_register_shader(&line_vertex_path, &line_fragment_path);
    graphics.line_pipeline = line_pipeline_create(graphics.projection_mat, line_shader, memory_context.persistent_heap);

    graphics.valid = true;

    mint_logger_register_channel(mint_log_default(), MINT_LOG_GRAPHICS, MINT_LOG_INFO);
    ENGINE_INFO("Initialized Mint Graphics with Rendering pipeline (default shaders)");
}

void mint_graphics_shutdown()
{
    if (!graphics.valid)
    {
        return;
    }
    shape2D_pipeline_destroy(&graphics.rectangle_pipeline);
    graphics = (Graphics){0};
    ENGINE_INFO("Shutdown Mint Graphics");
}

void mint_draw_rectangle_u(Rectangle_Render instance, Rectangle_Uniform uniform)
{
    if (!graphics.valid)
    {
        return;
    }
    shape2D_pipeline_add(&graphics.rectangle_pipeline, instance, uniform);
}


void mint_draw_circle_u(Circle_Render instance, Circle_Uniform uniform)
{
    if (!graphics.valid)
    {
        return;
    }
    shape2D_pipeline_add(&graphics.circle_pipeline, instance, uniform);
}

void mint_draw_line_u(Line_Render instance, Line_Uniform uniform)
{
    if (!graphics.valid)
    {
        return;
    }
    line_pipeline_add(&graphics.line_pipeline, instance, uniform);
}

void mint_draw_outlined_rectangle_u(Rectangle_Render rect, f32 thickness, Line_Uniform uniform)
{
    Rectangle r = *(Rectangle*)(rect.rect);
    Vec2 half = vec2(r.size.x * 0.5f, r.size.y * 0.5f);

    Vec2 corners[4] = {
        {-half.x, -half.y},
        { half.x, -half.y},
        { half.x,  half.y},
        {-half.x,  half.y},
    };

    f32 c = cosf(rect.rotation);
    f32 s = sinf(rect.rotation);

    for (u32 i = 0; i < 4; i++)
    {
        Vec2 p = corners[i];
        corners[i] = vec2(
            r.pos.x + p.x * c - p.y * s,
            r.pos.y + p.x * s + p.y * c
        );
    }

    mint_draw_line_u(line_render_create(rect.depth, corners[0], corners[1], rect.color, thickness), uniform);
    mint_draw_line_u(line_render_create(rect.depth, corners[1], corners[2], rect.color, thickness), uniform);
    mint_draw_line_u(line_render_create(rect.depth, corners[2], corners[3], rect.color, thickness), uniform);
    mint_draw_line_u(line_render_create(rect.depth, corners[3], corners[0], rect.color, thickness), uniform);
}

void mint_draw_outlined_circle_u(Circle_Render circle, f32 thickness, Line_Uniform uniform)
{
    Circle c = *(Circle*)(circle.circle);
    const f32 radius = c.radius * 0.5f;

    u32 segments = (u32)(TWO_PI * radius / 6.0f);
    if (segments < 12)
    {
        segments = 12;
    }
    else if (segments > 128)
    {
        segments = 128;
    }

    const f32 step = (2.0f * M_PI) / (f32)segments;

    for (u32 i = 0; i < segments; i++)
    {
        f32 a0 = step * (f32)i;
        f32 a1 = step * (f32)((i + 1) % segments);

        Vec2 p0 = vec2(
            c.center.x + cosf(a0) * radius,
            c.center.y + sinf(a0) * radius
        );

        Vec2 p1 = vec2(
            c.center.x + cosf(a1) * radius,
            c.center.y + sinf(a1) * radius
        );

        Line_Render line = line_render_create(
            circle.depth,
            p0,
            p1,
            circle.color,
            thickness
        );

        mint_draw_line_u(line, uniform);
    }
}

void mint_render()
{
    if (!graphics.valid)
    {
        return;
    }

    Vec2 window_size = mint_window_get_fbsize(mint_window_main());
    if (window_size.x > 0 && window_size.y > 0 && (window_size.x != graphics.win_width || window_size.y != graphics.win_height))
    {
        graphics.win_width = window_size.x;
        graphics.win_height = window_size.y;
        glViewport(0, 0, (GLsizei)window_size.x, (GLsizei)window_size.y);
        graphics.projection_mat = mat3_ortho((f32)window_size.x, (f32)window_size.y);
        graphics.rectangle_pipeline.projection = graphics.projection_mat;
        graphics.circle_pipeline.projection = graphics.projection_mat;
        graphics.line_pipeline.projection = graphics.projection_mat;
    }

    GRAPHICS_TRACE("Beginning frame render...");
    glClearColor(0.08f, 0.08f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    graphics.rectangle_pipeline.camera_zoom = graphics.cam_zoom;
    graphics.rectangle_pipeline.camera_pos = graphics.cam_pos;
    graphics.circle_pipeline.camera_zoom = graphics.cam_zoom;
    graphics.circle_pipeline.camera_pos = graphics.cam_pos;
    graphics.line_pipeline.camera_zoom = graphics.cam_zoom;
    graphics.line_pipeline.camera_pos = graphics.cam_pos;

    shape2D_pipeline_render(&graphics.rectangle_pipeline);
    shape2D_pipeline_render(&graphics.circle_pipeline);
    line_pipeline_render(&graphics.line_pipeline);

    mint_window_swap_buffers(mint_window_main());
    GRAPHICS_TRACE("Frame Rendered!");
}
