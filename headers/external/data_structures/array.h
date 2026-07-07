#pragma once
#include"allocators/freelist.h"
#include"core/types.h"
// needed for clean macro expansion
#include"core/memory_context.h"

typedef enum 
{
    Array_Value,
    Array_Reference
} Array_Mode;

typedef struct 
{
    Freelist* heap;
    Array_Mode mode;
    u64 data_size;
    u64 data_alignment;
    u64 length;
    u64 capacity;
    /*
    *   In value mode it is treated as a u8*
    *   In reference mode it is treated as a void**
    */
    void* data;
} Array;

#define ARRAY_BASE_RESERVE 8
#define arr_create(T, mode) (array_create(memory_context.persistent_heap, (mode), sizeof(T), alignof(T), ARRAY_BASE_RESERVE))
#define arr_create_reserve(T, mode, base_reserve) (array_create(memory_context.persistent_heap, (mode), sizeof(T), alignof(T), (base_reserve)))
#define arr_create_custom(heap, T, mode, base_reserve) (array_create((heap), (mode), sizeof(T), alignof(T), (base_reserve)))

Array* array_create(Freelist* heap, const Array_Mode mode, const u64 data_size, const u64 data_alignment, const u64 capacity);
void array_destroy(Array* array);

void array_push(Array* array, const void* data);
void array_push_bytes(Array* array, const void* data, const u64 size);
void array_insert(Array* array, const void* data, const u64 index);
void array_set(Array* array, const void* data, const u64 index);

void array_clear(Array* array);
b8 array_pop(Array* array, void* out);
void array_remove(Array* array, const u64 index, void* out);
void array_swap_remove(Array* array, const u64 index, void* out);

void* array_get(Array* array, const u64 index);
void* array_back(Array* array);
void* array_front(Array* array);
b8 array_contains(Array* array, const void* data);
u64 array_index_of(Array* array, const void* data);

void array_reserve(Array* array, u64 capacity);
