#pragma once
#include"math/mat3.h"
#include"math/vec2.h"
#include"data_structures/hashmap.h"
#include"graphics/gpu/graphics_program.h"
#include"graphics/pipeline/rectangle/instance.h"
#include"graphics/pipeline/rectangle/uniform.h"
#include"graphics/gpu/vbo.h"
#include"graphics/gpu/ebo.h"

/*
 *  Instanced rectangle draw pipeline: shared unit-quad mesh, program, camera
 *  uniforms, and batches keyed by Rectangle_Uniform (heap-backed hashmap + list).
 */
typedef struct
{
    Graphics_Program program;
    VBO mesh_vbo;
    EBO mesh_ebo;
    Mat3 projection;
    f32 cam_zoom;
    Vec2 cam_pos;
    Hashmap batches;
    Array* batch_list;
    Freelist* heap;
} Rectangle_Pipeline;

/*
 *  Build mesh buffers, program (compile), and empty batch storage on heap.
 *  Returns a zeroed pipeline (heap NULL) if heap/shader is NULL or compile fails.
 *  Shader remains owned by File Center.
 */
Rectangle_Pipeline rectangle_pipeline_create(Mat3 projection, Shader* shader, Freelist* heap);

/*
 *  Destroy all batches (VAO/VBO + freelist uniform keys), mesh buffers, program,
 *  and hashmap/array. Does not freelist_free the pipeline struct itself.
 */
void rectangle_pipeline_destroy(Rectangle_Pipeline* pipeline);

/*
 *  Queue one instance into the batch for uniform (creates batch on first use).
 *  Instances are cleared after rectangle_pipeline_render draws them.
 */
void rectangle_pipeline_add(Rectangle_Pipeline* pipeline, Rectangle instance, Rectangle_Uniform uniform);

/*
 *  Bind program, set projection/cam uniforms, upload and draw each non-empty
 *  batch with glDrawElementsInstanced, then reset batches. Recompiles if
 *  shader->dirty is set.
 */
void rectangle_pipeline_render(Rectangle_Pipeline* pipeline);
