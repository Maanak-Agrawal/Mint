#pragma once
#include "graphics/camera.h"
#include "graphics/pipeline/pipeline_spec.h"
#include "graphics/gpu/graphics_program.h"
#include "graphics/pipeline/gpu_buffer.h"

typedef struct
{
    Graphics_Program program;
    Pipeline_Spec spec;
    Mat3* projection;
    Camera* camera;
    Pipeline_GPU_Buffer* gpu_buffer;
} Line_Pipeline;

Line_Pipeline line_pipeline_create(Mat3* projection, Shader* shader, Camera* camera);
void line_pipeline_destroy(Line_Pipeline* pipeline);

/*
    This whole function changes completely; I want to upgrade this a lot.
    Basically, we can combine N CPU buffers into 1 GPU write, and do this
    using essentially a cross hardware `memcpy`. Then we can issue
    N draw calls, and swap uniforms everytime.
    We increase the CPU over-head ever so slightly, but we decrease
    the number of CPU -> GPU writes drastically, so its very worth it.
*/
void line_pipeline_render(Line_Pipeline* pipeline);

void line_pipeline_link_quad_mesh(VAO* vao, u64 instance_count);
void line_pipeline_link_instance_data(VAO* vao, u64 instance_count);

