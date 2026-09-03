#include"graphics/graphics.h"
#include "core/logger.h"
#include "file_center/config.h"
#include "graphics/camera.h"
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
#include "graphics/ecs/rectangle_system.h"
#include "graphics/ecs/circle_system.h"

typedef struct 
{
    b8 valid;
    u32 win_height;
    u32 win_width;
    Camera camera;

    Mat3 projection_mat;
    Shape2D_Pipeline rectangle_pipeline;
    Shape2D_Pipeline circle_pipeline;
    Line_Pipeline line_pipeline;

    Rectangle_Graphics_System rectangle_ecs_system;
    Circle_Graphics_System circle_ecs_system;
} Graphics;

static Graphics graphics;

void mint_graphics_init(const char* config_path)
{

    graphics = (Graphics){0};
    if (!gladLoadGL())
    {
        GRAPHICS_ERROR("Failed to load OpenGL via GLAD");
        return;
    }
    glEnable(GL_DEPTH_TEST); 

    Config* config = fc_config_load(config_path);
    if (config != NULL) 
    {
        if (config_get_bool(config, "logging"))
        {
            mint_logger_register_channel(mint_log_default(), MINT_LOG_GRAPHICS, config_get_string(config, "log_level").chars);
        }
    
        graphics.camera = camera_create(config_get_vec2(config, "camera_start_pos"), config_get_f32(config, "camera_zoom"));
    }
    else
    {
        mint_logger_register_channel(mint_log_default(), MINT_LOG_GRAPHICS, "info");
        graphics.camera = camera_create(vec2(0.0, 0.0), 1.0);
    }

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
        GRAPHICS_ERROR("Failed to create circle pipeline");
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

    // ECS system creation:
    graphics.rectangle_ecs_system = rectangle_system_create();
    graphics.circle_ecs_system = circle_system_create();

    graphics.valid = true;
}

void mint_graphics_shutdown()
{
    if (!graphics.valid)
    {
        return;
    }
    shape2D_pipeline_destroy(&graphics.rectangle_pipeline);
    shape2D_pipeline_destroy(&graphics.circle_pipeline);
    line_pipeline_destroy(&graphics.line_pipeline);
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
    if (!graphics.valid)
    {
        return;
    }

    Rectangle_Geometry r = *(Rectangle_Geometry*)(rect.rect);
    Vec2 center = rect_center(r);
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
            center.x + p.x * c - p.y * s,
            center.y + p.x * s + p.y * c
        );
    }

    mint_draw_line_u(line_render_create(rect.depth, corners[0], corners[1], rect.color, thickness), uniform);
    mint_draw_line_u(line_render_create(rect.depth, corners[1], corners[2], rect.color, thickness), uniform);
    mint_draw_line_u(line_render_create(rect.depth, corners[2], corners[3], rect.color, thickness), uniform);
    mint_draw_line_u(line_render_create(rect.depth, corners[3], corners[0], rect.color, thickness), uniform);
}

void mint_draw_outlined_circle_u(Circle_Render circle, f32 thickness, Line_Uniform uniform)
{
    if (!graphics.valid)
    {
        return;
    }

    Circle_Geometry c = *(Circle_Geometry*)(circle.circle);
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

    const f32 step = (2.0f * MINT_PI) / (f32)segments;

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


void mint_draw_arrow_u(Line_Render line, Line_Uniform uniform)
{
    if (!graphics.valid)
    {
        return;
    }

    mint_draw_line_u(line, uniform);

    Vec2 dir = vec2_norm(vec2_sub(line.end, line.start));
    Vec2 perp = vec2(-dir.y, dir.x);

    Vec2 tip = line.end;

    f32 size = 20.0f;
    f32 width = 10.0f;

    Line_Render arrow = line;

    arrow.start = tip;
    arrow.end = vec2_add(
        vec2_sub(tip, vec2_scale(dir, size)),
        vec2_scale(perp, width)
    );
    mint_draw_line_u(arrow, uniform);

    arrow.end = vec2_sub(
        vec2_sub(tip, vec2_scale(dir, size)),
        vec2_scale(perp, width)
    );
    mint_draw_line_u(arrow, uniform);
}

Camera* mint_get_camera()
{
    return graphics.valid ? &graphics.camera : NULL;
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
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    graphics.rectangle_pipeline.camera_zoom = graphics.camera.zoom;
    graphics.rectangle_pipeline.camera_pos = graphics.camera.pos;

    graphics.circle_pipeline.camera_zoom = graphics.camera.zoom;
    graphics.circle_pipeline.camera_pos = graphics.camera.pos;

    graphics.line_pipeline.camera_zoom = graphics.camera.zoom;
    graphics.line_pipeline.camera_pos = graphics.camera.pos;

    shape2D_pipeline_render(&graphics.rectangle_pipeline);
    rectangle_system_render(&graphics.rectangle_ecs_system);

    shape2D_pipeline_render(&graphics.circle_pipeline);
    circle_system_render(&graphics.circle_ecs_system);

    line_pipeline_render(&graphics.line_pipeline);
    mint_window_swap_buffers(mint_window_main());
    GRAPHICS_TRACE("Frame Rendered!");
}
