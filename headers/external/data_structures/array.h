#include"allocators/freelist.h"
#include"core/memory_context.h"
#include"core/types.h"

typedef struct Array Array;
typedef enum 
{
    Array_Value,
    Array_Reference
} Array_Mode;

#define ARRAY_BASE_RESERVE 8
#define arr_create(T, mode) (array_create(sizeof(T), alignof(T), ARRAY_BASE_RESERVE, (mode), memory_context.persistent_heap))
#define arr_create_reserve(T, mode, base_reserve) (array_create(sizeof(T), alignof(T), (base_reserve), (mode), memory_context.persistent_heap))
#define arr_create_custom(T, mode, base_reserve, heap) (array_create(sizeof(T), alignof(T), (base_reserve), (mode), (heap)))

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
