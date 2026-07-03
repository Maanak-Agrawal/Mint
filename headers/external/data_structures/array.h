#include"allocators/freelist.h"
#include "core/types.h"

/*
 * Instance variables:
 * 1) Data alignment
 * 2) Data size
 * 3) Data (pointer)
 * 4) Capacity
 * 5) size
 * 6) Heap (default to global heap if not provided)
 * 7) By value // whether we are storing by value or by reference
 *
 *
 *
 * Methods:
 * init
 * destroy
 * push_back
 * pop_back
 * swap_remove
 * remove
 * get
 * insert
 * set
 * reserve
 * contains
 * index_of
 * back
 * front 
 * clear
 * iterator
 *
 */

typedef struct Array Array;
typedef enum 
{
    Array_Value,
    Array_Reference
} Array_Mode;

#define ARRAY_BASE_RESERVE 8


Array* array_create(const u64 data_size, const u64 data_alignment, const u64 capacity, const Array_Mode mode, Freelist* heap);
void array_destroy(Array* array);

void array_push(Array* array, const void* data);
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
