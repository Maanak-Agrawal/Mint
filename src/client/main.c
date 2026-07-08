#include"core/time.h"
#include"core/logger.h"
#include"core/memory_context.h"
#include"core/window.h"
#include"core/file.h"
#include"core/math/mat3.h"
#include"core/math/vec2.h"
#include"graphics/gpu/graphics_program.h"
#include"graphics/pipeline/rectangle/pipeline.h"
#include"graphics/pipeline/rectangle/instance.h"
#include"graphics/pipeline/rectangle/uniform.h"
#include<glad/glad.h>

// Main function meant for testing. Main should be client defined.
int main()
{
    mint_logger_init();
    mint_time_init();
    mint_memory_context_init();
    mint_window_init(800, 800, "Mint");
    mint_window_set_vsync(true);

    if (!gladLoadGL())
    {
        mint_log("Failed to initialize OpenGL");
        mint_window_shutdown();
        mint_memory_context_shutdown();
        mint_logger_shutdown();
        return 1;
    }

    u32 width, height;
    mint_window_get_size(&width, &height);

    Mat3 projection = mat3_from_values(
        2.0f / (f32)width,  0.0f,                 0.0f,
        0.0f,               2.0f / (f32)height,     0.0f,
       -1.0f,              -1.0f,                 1.0f
    );

    Mint_File_Handle vertex_shader = file_open("src/graphics/pipeline/rectangle/rectangle.vert", FILE_READ);
    Mint_File_Handle fragment_shader = file_open("src/graphics/pipeline/rectangle/rectangle.frag", FILE_READ);


    GRAPHICS_LOG("Vertex shader path: src/graphics/pipeline/rectangle/rectangle.vert");
    GRAPHICS_LOG("Fragment shader path: src/graphics/pipeline/rectangle/rectangle.frag");

    Rectangle_Pipeline* pipeline = rectangle_pipeline_create(
        projection,
        &vertex_shader,
        &fragment_shader,
        memory_context.persistent_heap
    );

    graphics_program_bind(&pipeline->program);
    graphics_program_set_uniformf(&pipeline->program, "cam_zoom", 1.0f);
    graphics_program_set_uniform2f(&pipeline->program, "cam_pos", vec2(0.0f, 0.0f));
    graphics_program_unbind();

    f32 color[3] = { 0.9f, 0.3f, 0.3f };
    Rectangle rect = rectangle_create(
        0,
        vec2((f32)width * 0.5f, (f32)height * 0.5f),
        vec2(200.0f, 200.0f),
        color,
        0
    );

    glClearColor(0.08f, 0.08f, 0.1f, 1.0f);

    Mint_Time start = time_now();
    u64 f = 0;
    while (!mint_window_should_close())
    {
        glClearColor(0.08f, 0.08f, 0.1f, 1.0f);
        mint_window_poll_events();

        glClear(GL_COLOR_BUFFER_BIT);
        rect.rotation += 0.05;
        rect.size.x += 0.05;
        rect.size.y += 0.025;
        for (int i = 0; i < 1000000; i++)
        {
            rectangle_pipeline_add(pipeline, rect, rectangle_uniform_create());
        }
        rectangle_pipeline_render(pipeline);
        mint_window_swap_buffers();
        Mint_Time temp = time_now();
        if (time_to_s(temp - start) >= 1)
        {
            break;
        }
        f++;
    }
    mint_log("%u Frames in 1 second", f);

    rectangle_pipeline_destroy(pipeline);
    file_close(&vertex_shader);
    file_close(&fragment_shader);

    mint_window_shutdown();
    mint_memory_context_shutdown();
    mint_logger_shutdown();
    return 0;
}
