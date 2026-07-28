#pragma once
#include"data_structures/hashmap.h"
#include"graphics/gpu/graphics_program.h"
#include"graphics/pipeline/line/instance.h"
#include"graphics/pipeline/line/uniform.h"
#include"graphics/gpu/vbo.h"
#include"graphics/gpu/ebo.h"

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
} Line_Pipeline;

Line_Pipeline line_pipeline_create(Mat3 projection, Shader* shader, Freelist* heap);
void line_pipeline_destroy(Line_Pipeline* pipeline);
void line_pipeline_add(Line_Pipeline* pipeline, Line_Render instance, Line_Uniform uniform);
void line_pipeline_render(Line_Pipeline* pipeline);

