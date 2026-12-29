#pragma once
#include "graphics/camera.h"
#include "graphics/cpu_storage/registry.h"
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
void line_pipeline_render(Line_Pipeline* pipeline, Mint_Graphics_CPU_Storage_Registry* registry);

void line_pipeline_link_quad_mesh(VAO* vao, u64 instance_count);
void line_pipeline_link_instance_data(VAO* vao, u64 instance_count);
void line_pipeline_hotswap(Line_Pipeline* pipeline);
