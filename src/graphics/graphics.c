#include "graphics/graphics.h"
#include "core/logger.h"
#include "data_structures/string.h"
#include "file_center/config.h"
#include "file_center/hotswap/hotswap.h"
#include "file_center/file_center.h"
#include "window/window.h"
#include "math/constants.h"
#include "math/mat3.h"
#include "math/vec2.h"
#include <glad/glad.h>
#include "graphics/camera.h"
#include "graphics/pipeline/line/instance.h"
#include "graphics/pipeline/line/pipeline.h"
#include "graphics/pipeline/shape/instance.h"
#include "graphics/pipeline/shape/pipeline.h"
#include "graphics/ecs/rectangle_system.h"
#include "graphics/ecs/circle_system.h"
#include "graphics/cpu_storage/registry.h"
#include "graphics/cpu_storage/thread_storage.h"
#include "graphics/log.h"

typedef struct 
{
    b8 valid;
    Config* config;
    u32 win_height;
    u32 win_width;
    Camera camera;
    Mat3 projection_mat;

    Mint_Graphics_CPU_Storage_Registry* storage_registry;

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
    GRAPHICS_ASSERT(gladLoadGL(), "Failed to load OpenGL via GLAD");
    glEnable(GL_DEPTH_TEST); 

    graphics.config = fc_config_load(config_path);
    if (graphics.config != NULL)
    {
        mint_logger_register_channel_config(mint_default_logger(), MINT_LOG_GRAPHICS, graphics.config);
        graphics.camera = camera_create(config_get_vec2(graphics.config, "camera_start_pos"), config_get_f32(graphics.config, "camera_zoom"));
        String_View conf_path_sv = string_view_from_cstr(config_path);
        hotswap_register(&conf_path_sv, ASSET_TYPE_CONFIG);
    }
    else
    {
        mint_logger_register_channel(mint_default_logger(), MINT_LOG_GRAPHICS, "info");
        graphics.camera = camera_create(vec2(0.0, 0.0), 1.0);
    }

    Vec2 window_size = mint_window_get_fbsize(mint_window_main());
    graphics.win_width = (u32)window_size.x;
    graphics.win_height = (u32)window_size.y;
    GRAPHICS_ASSERT(graphics.win_width != 0 && graphics.win_height != 0, "Invalid window size %ux%u", graphics.win_width, graphics.win_height);

    glViewport(0, 0, (GLsizei)graphics.win_width, (GLsizei)graphics.win_height);
    graphics.projection_mat = mat3_ortho((f32)graphics.win_width, (f32)graphics.win_height);

    graphics.storage_registry = mint_graphics_cpu_storage_registry_create();
    GRAPHICS_ASSERT(graphics.storage_registry != NULL, "could not allocate storage registry on persistent arena");

    String_View shape2D_vertex_path = string_view_from_cstr("shape/shape2D.vert");
    String_View rectangle_fragment_path = string_view_from_cstr("shape/rectangle.frag");
    Shader* rectangle_shader = shader_load(shape2D_vertex_path.chars, rectangle_fragment_path.chars);
    GRAPHICS_ASSERT(rectangle_shader != NULL, "Failed to load rectangle shaders");
    hotswap_register_shader(&shape2D_vertex_path, &rectangle_fragment_path);
    graphics.rectangle_pipeline = shape2D_pipeline_create(&graphics.projection_mat, rectangle_shader, &graphics.camera);

    String_View circle_fragment_path = string_view_from_cstr("shape/circle.frag");
    Shader* circle_shader = shader_load(shape2D_vertex_path.chars, circle_fragment_path.chars);
    GRAPHICS_ASSERT(circle_shader != NULL, "Failed to load circle shaders");
    hotswap_register_shader(&shape2D_vertex_path, &circle_fragment_path);
    graphics.circle_pipeline = shape2D_pipeline_create(&graphics.projection_mat, circle_shader, &graphics.camera);

    String_View line_vertex_path = string_view_from_cstr("line/line.vert");
    String_View line_fragment_path = string_view_from_cstr("line/line.frag");
    Shader* line_shader = shader_load(line_vertex_path.chars, line_fragment_path.chars);
    GRAPHICS_ASSERT(line_shader != NULL, "Failed to load line shaders");
    hotswap_register_shader(&line_vertex_path, &line_fragment_path);
    graphics.line_pipeline = line_pipeline_create(&graphics.projection_mat, line_shader, &graphics.camera);

    // ECS system creation:
    graphics.rectangle_ecs_system = rectangle_system_create();
    graphics.circle_ecs_system = circle_system_create();

    GRAPHICS_INFO("Graphics initialized!");
    graphics.valid = true;
}

void mint_graphics_shutdown()
{
    if (!graphics.valid)
    {
        GRAPHICS_WARNING("mint_graphics_shutdown: Graphics not initialized");
        return;
    }
    shape2D_pipeline_destroy(&graphics.rectangle_pipeline);
    shape2D_pipeline_destroy(&graphics.circle_pipeline);
    line_pipeline_destroy(&graphics.line_pipeline);
    graphics = (Graphics){0};
    GRAPHICS_INFO("Shutdown Mint Graphics");
}

void mint_graphics_hotswap()
{
    if (!graphics.valid)
    {
        GRAPHICS_WARNING("mint_graphics_hotswap: Graphics not initialized");
        return;
    }
    shape2D_pipeline_hotswap(&graphics.circle_pipeline);
    shape2D_pipeline_hotswap(&graphics.rectangle_pipeline);
    line_pipeline_hotswap(&graphics.line_pipeline);

    if (graphics.config == NULL || !graphics.config->dirty)
    {
        return;
    }

    GRAPHICS_INFO("Reloading Graphcis Config");
    graphics.config->dirty = false;
    mint_logger_update_channel_config(MINT_LOG_GRAPHICS, graphics.config);
    graphics.camera.zoom = config_get_f32(graphics.config, "camera_zoom");
}

void mint_draw_rectangle_u(Rectangle_Render instance, Rectangle_Uniform uniform)
{
    if (!graphics.valid)
    {
        GRAPHICS_WARNING("mint_draw_rectangle_u: Graphics not initialized");
        return;
    }
    // add into thread-local storage through registry.
    cpu_storage_write(
        graphics.rectangle_pipeline.spec.id,
        graphics_get_cpu_storage(graphics.rectangle_pipeline.spec, graphics.storage_registry),
        &uniform, &instance
    );
}


void mint_draw_circle_u(Circle_Render instance, Circle_Uniform uniform)
{
    if (!graphics.valid)
    {
        GRAPHICS_WARNING("mint_draw_circle_u: Graphics not initialized");
        return;
    }
    // add into thread-local storage through registry.
    cpu_storage_write(
        graphics.circle_pipeline.spec.id,
        graphics_get_cpu_storage(graphics.circle_pipeline.spec, graphics.storage_registry),
        &uniform, &instance
    );
}

void mint_draw_line_u(Line_Render instance, Line_Uniform uniform)
{
    if (!graphics.valid)
    {
        GRAPHICS_WARNING("mint_draw_line_u: Graphics not initialized");
        return;
    }
    // add into thread-local storage through registry.
    cpu_storage_write(
        graphics.line_pipeline.spec.id,
        graphics_get_cpu_storage(graphics.line_pipeline.spec, graphics.storage_registry),
        &uniform, &instance
    );
}

void mint_draw_outlined_rectangle_u(Rectangle_Render rect, f32 thickness, Line_Uniform uniform)
{
    if (!graphics.valid)
    {
        GRAPHICS_WARNING("mint_draw_outlined_rectangle_u: Graphics not initialized");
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

    for (u32 i = 0; i < 4; i++)
    {
        Vec2 a = corners[i];
        Vec2 b = corners[(i + 1) % 4];
        Vec2 dir = vec2_norm(vec2_sub(b, a));
        f32 extension = thickness * 0.5f;
        a = vec2_sub(a, vec2_scale(dir, extension));
        b = vec2_add(b, vec2_scale(dir, extension));
        mint_draw_line_u(line_render_create(rect.depth, a, b, rect.color, thickness), uniform);
    }
}

void mint_draw_outlined_circle_u(Circle_Render circle, f32 thickness, Line_Uniform uniform)
{
    if (!graphics.valid)
    {
        GRAPHICS_WARNING("mint_draw_outlined_circle_u: Graphics not initialized");
        return;
    }

    Circle_Geometry c = *(Circle_Geometry*)(circle.circle);
    const f32 radius = c.radius;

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
        GRAPHICS_WARNING("mint_draw_arrow_u: Graphics not initialized");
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
        GRAPHICS_WARNING("mint_render: Graphics not initialized");
        return;
    }

    Vec2 window_size = mint_window_get_fbsize(mint_window_main());
    if (window_size.x > 0 && window_size.y > 0 && (window_size.x != graphics.win_width || window_size.y != graphics.win_height))
    {
        graphics.win_width = window_size.x;
        graphics.win_height = window_size.y;
        glViewport(0, 0, (GLsizei)window_size.x, (GLsizei)window_size.y);
        graphics.projection_mat = mat3_ortho((f32)window_size.x, (f32)window_size.y);
    }

    GRAPHICS_TRACE("Beginning frame render...");
    glClearColor(0.08f, 0.08f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    rectangle_system_render(&graphics.rectangle_ecs_system);
    circle_system_render(&graphics.circle_ecs_system);

    shape2D_pipeline_render(&graphics.rectangle_pipeline, graphics.storage_registry);
    shape2D_pipeline_render(&graphics.circle_pipeline, graphics.storage_registry);
    line_pipeline_render(&graphics.line_pipeline, graphics.storage_registry);
    mint_graphics_cpu_storage_clear(graphics.storage_registry);

    mint_window_swap_buffers(mint_window_main());
    GRAPHICS_TRACE("Frame Rendered!");
}
