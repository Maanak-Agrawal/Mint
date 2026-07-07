#pragma once
#include"core/math/mat3.h"
#include"core/file.h"
#include"allocators/freelist.h"
#include"data_structures/hashmap.h"
#include"graphics/gpu/graphics_program.h"
#include"graphics/gpu/vbo.h"
#include"graphics/pipeline/rectangle/instance.h"
#include"graphics/pipeline/rectangle/uniform.h"

typedef struct
{
    Graphics_Program program;
    VBO quad_vbo;
    Mat3 projection;
    Hashmap batches;
    Array* batch_list;
    Freelist* heap;
} Rectangle_Pipeline;

Rectangle_Pipeline* rectangle_pipeline_create(Mat3 projection, Mint_File_Handle* vertex_shader, Mint_File_Handle* fragment_shader, Freelist* heap);
void rectangle_pipeline_destroy(Rectangle_Pipeline* pipeline);
void rectangle_pipeline_add(Rectangle_Pipeline* pipeline, Rectangle instance, Rectangle_Uniform uniform);
void rectangle_pipeline_render(Rectangle_Pipeline* pipeline);
