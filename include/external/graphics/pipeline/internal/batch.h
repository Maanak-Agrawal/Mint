#pragma once
#include"core/types.h"
#include"data_structures/array.h"
#include"graphics/gpu/vao.h"
#include"graphics/gpu/vbo.h"
#include"graphics/gpu/graphics_program.h"

/*
 *  Callback: append one instance into the batch byte array.
 */
typedef void (*Serialize)(void* instance, Array* bytes);
#define Serialize_declare(name) (void (name)(void* instance, Array* bytes))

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
    Serialize serializer;
    Set_Uniforms uniform_setter;
    VBO vbo;
    VAO vao;
    Array* bytes;
    void* uniform;
    u64 instance_count;

#if defined(GRAPHICS_DEBUG) || defined(DEBUG)
    u64 highest_instance_count;
#endif

} Batch;

/*
 *  Allocate byte array + VAO/VBO (initial VBO size 1, GL_DYNAMIC_READ, no
 *  glBufferData until first orphan), run linker, store uniform pointer.
 */
Batch batch_create(Freelist* heap, void* uniform, Serialize serializer, Set_Uniforms uniform_setter, VAO_Link linker);

/*
 *  Destroy VAO, VBO, and byte array. Does not free uniform (pipeline owns that).
 */
void batch_destroy(Batch* batch);

/*
 *  Clear serialized bytes and instance_count (called after each draw).
 */
void batch_reset(Batch* batch);

/*
 *  Serialize instance into bytes and increment instance_count.
 */
void batch_add(Batch* batch, void* instance);

/*
 *  Bind batch VAO/VBO, orphan+upload if needed, then call uniform_setter.
 *  No-op when instance_count is 0.
 */
void batch_upload(Batch* batch, Graphics_Program* program);
