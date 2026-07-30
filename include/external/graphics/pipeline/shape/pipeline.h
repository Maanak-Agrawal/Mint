#pragma once
#include"data_structures/hashmap.h"
#include"graphics/gpu/graphics_program.h"
#include"graphics/pipeline/shape/instance.h"
#include"graphics/pipeline/shape/uniform.h"
#include"graphics/gpu/vbo.h"
#include"graphics/gpu/ebo.h"

// The passed in position is the center of the rendered shape. e.g. rectangle at 200, 200, with size 100, 100 will span from 150, 150 -> 250, 250,
typedef struct
{
    Graphics_Program program;
    VBO mesh_vbo;
    EBO mesh_ebo;
    Hashmap batches;
    Array* batch_list;
    Freelist* heap;
    Mat3 projection;
    Vec2 camera_pos;
    f32 camera_zoom;
} Shape2D_Pipeline;

Shape2D_Pipeline shape2D_pipeline_create(Mat3 projection, Shader* shader, Freelist* heap);
void shape2D_pipeline_destroy(Shape2D_Pipeline* pipeline);
void shape2D_pipeline_add(Shape2D_Pipeline* pipeline, Shape2D_Render instance, Shape2D_Uniform uniform);
void shape2D_pipeline_render(Shape2D_Pipeline* pipeline);
