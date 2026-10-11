#pragma once
#include"core/types.h"
#include"data_structures/array.h"
#include"graphics/gpu/vao.h"
#include"graphics/gpu/vbo.h"
#include"graphics/gpu/graphics_program.h"

/*
 *  Callback: apply per-batch uniforms after upload (may be a no-op).
 */
typedef void (*Set_Uniforms)(void* uniform, Graphics_Program* program);
#define Set_Uniforms_declare(name) (void (name)(void* uniform, Graphics_Program* program))

/*
 *  Callback: link instance VBO attribs on the batch VAO at create time.
 */
typedef void (*VAO_Link)(VAO* vao, VBO* vbo);
#define VAO_Link_declare(name) (void (name)(VAO* vao, VBO* vbo))

/*
 *  Generic instanced batch: serialized instance bytes, dynamic VBO, VAO,
 *  and hooks for serialize / uniform set / attrib link. Shared mesh EBO is
 *  owned by the pipeline, not the batch.
 */
typedef struct
{
    Set_Uniforms uniform_setter;
    VBO vbo;
    VAO vao;
} GPU_Batch;

/*
 *  Allocate byte array + VAO/VBO (initial VBO size 1, GL_DYNAMIC_READ, no
 *  glBufferData until first orphan), run linker
 */
GPU_Batch gpu_batch_create(Freelist* heap, void* uniform, Set_Uniforms uniform_setter, VAO_Link linker);

/*
 *  Destroy VAO & VBO
 */
void gpu_batch_destroy(GPU_Batch* batch);

/*
 * Take in a CPU_Batch side storage, and move data into the GPU. Take in the uniform that the batch will use as well; send data to the GPU here too
 * Calling gl_draw_...() is safe after this, assuming that the call is correct.
 */
void gpu_batch_upload(GPU_Batch* gpu_batch, CPU_Batch* cpu_batch, void* uniform, Graphics_Program* program);
