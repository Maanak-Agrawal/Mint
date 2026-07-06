#pragma once
#include"core/types.h"
#include"data_structures/array.h"
#include"graphics/gpu/vao.h"
#include"graphics/gpu/vbo.h"
#include"graphics/gpu/graphics_program.h"

typedef void (*Serialize)(void* instance, Array* bytes);
#define Serialize_declare(name) (void (name)(void* instance, Array* bytes))

typedef void (*Set_Uniforms)(void* uniform, Graphics_Program* program);
#define Set_Uniforms_declare(name) (void (name)(void* uniform, Graphics_Program* program))

typedef void (*VAO_Link)(VAO* vao, VBO* vbo);
#define VAO_Link_declare(name) (void (name)(VAO* vao, VBO* vbo))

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


Batch batch_create(Freelist* heap, void* uniform, Serialize serializer, Set_Uniforms uniform_setter, VAO_Link linker);
void batch_destroy(Batch* batch);
void batch_reset(Batch* batch);
void batch_add(Batch* batch, void* instance);
void batch_upload(Batch* batch, Graphics_Program* program);


