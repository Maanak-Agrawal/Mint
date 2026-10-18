#pragma once
#include "core/types.h"
#include "allocators/freelist.h"

/*
 *  Callback: append one instance into the batch byte array.
 */
typedef void (*Serialize)(void* instance, u8** bytes);
#define Serialize_declare(name) (void (name)(void* instance, u8** bytes))

/*
 *  Generic instanced batch: serialized instance bytes, dynamic VBO, VAO,
 *  and hooks for serialize / uniform set / attrib link. Shared mesh EBO is
 *  owned by the pipeline, not the batch.
 */
typedef struct
{
    Freelist* heap;
    Serialize serializer;
    u64 instance_count;

#if defined(GRAPHICS_DEBUG) || defined(DEBUG)
    u64 highest_instance_count;
#endif

    u8* bytes;
} Batch;

Batch batch_create(Freelist* heap, Serialize serializer);
void batch_destroy(Batch* batch);

// clears persistent heap memory owned by the batch
void batch_destroy(Batch* batch);

/*
 *  Clear serialized bytes and instance_count
 */
void batch_reset(Batch* batch);

/*
 *  Serialize instance into bytes and increment instance_count.
 */
void batch_add(Batch* batch, void* instance);

