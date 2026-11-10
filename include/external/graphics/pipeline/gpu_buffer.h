#pragma once
#include "graphics/mesh.h"
#include "graphics/gpu/graphics_program.h"
#include "graphics/gpu/vao.h"
typedef void (*Set_Uniforms)(void* uniform, Graphics_Program* program);
typedef void (*VAO_Link)(VAO* vao, u64 instance_offset);
typedef struct Pipeline_GPU_Buffer Pipeline_GPU_Buffer;

typedef struct
{
    void* uniform;
    u8* instance_data;
    u64 instance_count;
} Draw_Data;

typedef struct
{
    Draw_Data* draws; // buffer of draws
    u64 total_bytes;
} Frame_Draw_Data;

/*
    quad_linker will be called with the quad_vbo bound; vao function should work accordingly.
    instance_linker will be called with the instance_vbo bound; vao function should work accordingly.
 */
Pipeline_GPU_Buffer* pipeline_gpu_buffer_create(Mesh mesh, Set_Uniforms uniform_setter, VAO_Link quad_linker, VAO_Link instance_linker);
void pipeline_gpu_buffer_destroy(Pipeline_GPU_Buffer* buffer);
void pipeline_gpu_buffer_upload(Pipeline_GPU_Buffer* buffer, Frame_Draw_Data frame, u8 bytes_per_instance, Graphics_Program* program);

