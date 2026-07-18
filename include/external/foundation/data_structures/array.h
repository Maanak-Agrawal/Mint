#pragma once
#include"allocators/freelist.h"
#include"core/types.h"
// needed for clean macro expansion
#include"core/memory_context.h"

/*
 *  Element storage mode for Array.
 *  Array_Value:     stores copies of data_size bytes (memcmp for search).
 *  Array_Reference: stores void* slots only; does not own pointees (pointer == for search).
 */
typedef enum 
{
    Array_Value,
    Array_Reference
} Array_Mode;

/*
 *  Freelist-backed growable array.
 *  Header and data buffer are separate freelist allocations.
 *  In value mode, data is a dense u8* blob; in reference mode, void**.
 */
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

/*
 *  Create on memory_context.persistent_heap with ARRAY_BASE_RESERVE slots.
 *  T sets element size/align in value mode; reference mode slots are always sizeof(void*).
 */
#define arr_create(T, mode) (array_create(memory_context.persistent_heap, (mode), sizeof(T), alignof(T), ARRAY_BASE_RESERVE))

/*
 *  Same as arr_create with an explicit initial capacity.
 */
#define arr_create_reserve(T, mode, base_reserve) (array_create(memory_context.persistent_heap, (mode), sizeof(T), alignof(T), (base_reserve)))

/*
 *  Create on a caller-supplied freelist with an explicit initial capacity.
 */
#define arr_create_custom(heap, T, mode, base_reserve) (array_create((heap), (mode), sizeof(T), alignof(T), (base_reserve)))

/*
 *  Allocates Array header + zeroed data buffer on heap.
 *  Returns NULL on allocation failure.
 */
Array* array_create(Freelist* heap, const Array_Mode mode, const u64 data_size, const u64 data_alignment, const u64 capacity);

/*
 *  Clears, frees the data buffer and header.
 *  Reference mode never frees pointees — caller must free them separately.
 */
void array_destroy(Array* array);

/*
 *  Appends one element (copies bytes or stores pointer). Grows ×2 as needed.
 */
void array_push(Array* array, const void* data);

/*
 *  Appends size bytes. Requires Array_Value and data_size == 1; otherwise no-op.
 *  Grows until length + size fits.
 */
void array_push_bytes(Array* array, const void* data, const u64 size);

/*
 *  Inserts at index (0..length inclusive), shifting later elements right.
 */
void array_insert(Array* array, const void* data, const u64 index);

/*
 *  Overwrites the element at index (must be < length).
 */
void array_set(Array* array, const void* data, const u64 index);

/*
 *  Zeroes the used region and sets length to 0; capacity unchanged.
 */
void array_clear(Array* array);

/*
 *  Removes the last element. Always decrements length when non-empty.
 *  Returns true only if out != NULL (and a value was written); false if empty or out is NULL.
 */
b8 array_pop(Array* array, void* out);

/*
 *  Ordered remove at index; optionally copies the removed element to out.
 */
void array_remove(Array* array, const u64 index, void* out);

/*
 *  O(1) unordered remove: swaps with last, then pops. Optionally writes to out.
 */
void array_swap_remove(Array* array, const u64 index, void* out);

/*
 *  Returns a pointer into the buffer (value mode) or the stored void* (reference mode).
 *  NULL if out of range.
 */
void* array_get(Array* array, const u64 index);

/*
 *  Last element, or NULL if empty.
 */
void* array_back(Array* array);

/*
 *  First element, or NULL if empty.
 */
void* array_front(Array* array);

/*
 *  True if data matches an element (memcmp / pointer ==).
 */
b8 array_contains(Array* array, const void* data);

/*
 *  Index of first match, or (u64)-1 if not found.
 */
u64 array_index_of(Array* array, const void* data);

/*
 *  Ensures capacity >= requested; no-op if already large enough. New slots zeroed.
 */
void array_reserve(Array* array, u64 capacity);
