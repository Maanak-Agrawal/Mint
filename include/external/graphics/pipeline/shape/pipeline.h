#pragma once
#include "graphics/camera.h"
#include "graphics/cpu_storage/registry.h"
#include "graphics/pipeline/pipeline_spec.h"
#include "graphics/gpu/graphics_program.h"
#include "graphics/pipeline/gpu_buffer.h"

// The passed in position is the center of the rendered shape. e.g. rectangle at 200, 200, with size 100, 100 will span from 150, 150 -> 250, 250,
typedef struct
{
    Graphics_Program program;
    Pipeline_Spec spec;
    Mat3* projection;
    Camera* camera;
    Pipeline_GPU_Buffer* gpu_buffer;
} Shape2D_Pipeline;

Shape2D_Pipeline shape2D_pipeline_create(Mat3* projection, Shader* shader, Camera* camera);
void shape2D_pipeline_destroy(Shape2D_Pipeline* pipeline);
void shape2D_pipeline_render(Shape2D_Pipeline* pipeline, Mint_Graphics_CPU_Storage_Registry* registry);

void shape2D_pipeline_link_quad_mesh(VAO* vao, u64 instance_count);
void shape2D_pipeline_link_instance_data(VAO* vao, u64 instance_count);
void shape2D_pipeline_hotswap(Shape2D_Pipeline* pipeline);
