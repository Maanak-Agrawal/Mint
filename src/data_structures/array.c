#include"data_structures/array.h"
#include"allocators/freelist.h"
#include"core/memory.h"
#include<string.h>

struct Array
{
    Freelist* heap;
    Array_Mode mode;
    u64 data_size;
    u64 data_alignment;
    u64 length;
    u64 capacity;
    /*
    *   In value mode it is treated as a b8*
    *   In reference mode it is treated as a void**
    */
    void* data;
};

#define capacity_multiplier 2
#define element_size(arr) (arr->mode == Array_Reference ? sizeof(void*) : arr->data_size)


Array* array_create(const u64 data_size, const u64 data_alignment, const u64 capacity, const Array_Mode mode, Freelist* heap)
{
    Array* arr = flallocate(heap, Array, MINT_ALLOCATION_NONE);
    arr->data_alignment = data_alignment;
    arr->data_size = data_size;
    arr->heap = heap;
    arr->mode = mode;
    arr->capacity = capacity;
    arr->length = 0;
    u64 element_size = element_size(arr);
    arr->data = freelist_alloc(heap, capacity* element_size, data_alignment, MINT_ALLOCATION_ZERO);

    return arr;
}

void array_destroy(Array* array)
{
    if (array == NULL)
    {
        return;
    }

    Freelist* heap = array->heap;
    array_clear(array); // zero out array to make issues incredibly obvious.
    freelist_free(heap, (b8*)array->data);
    freelist_free(heap, (b8*)array);
}

void array_push(Array* array, const void* data)
{
    if (array == NULL || data == NULL)
    {
        return;
    }

    if (array->length >= array->capacity)
    {
        u64 element_size = element_size(array);
        array->data = freelist_realloc(array->heap, array->data, array->capacity * element_size, array->capacity * capacity_multiplier * element_size, array->data_alignment, MINT_ALLOCATION_ZERO);
        array->capacity *= capacity_multiplier;
    }

    if (array->mode == Array_Reference)
    {
        ((void**)(array->data))[array->length] = (void*)data;
    }
    else if (array->mode == Array_Value)
    {
        u8* dest = (u8*)(array->data) + (array->data_size * array->length);
        memcpy(dest, data, array->data_size);
    }
    array->length++;
}

void array_insert(Array* array, const void* data, const u64 index)
{
    if (array == NULL || data == NULL || index > array->length)
    {
        return;
    }

    if (array->length >= array->capacity)
    {
        u64 element_size = element_size(array);
        array->data = freelist_realloc(array->heap, array->data, array->capacity * element_size, array->capacity * capacity_multiplier * element_size, array->data_alignment, MINT_ALLOCATION_ZERO);
        array->capacity *= capacity_multiplier;
    }

    u8* arr_data = (u8*)(array->data);
    u32 element_size = element_size(array);
    u64 size = ((array->length - index) * element_size); 
    void* start = arr_data + index * element_size;
    void* to = arr_data + (index + 1) * element_size;
    memmove(to, start, size);

    if (array->mode == Array_Reference)
    {
        ((void**)(array->data))[index] = (void*)data;
    }
    else if (array->mode == Array_Value)
    {
        u8* dest = (u8*)(array->data) + (array->data_size * index);
        memcpy(dest, data, array->data_size);
    }
    array->length++;
}

void array_set(Array* array, const void* data, const u64 index)
{
    if (array == NULL || data == NULL || index >= array->length)
    {
        return;
    }

    if (array->mode == Array_Reference)
    {
        ((void**)(array->data))[index] = (void*)data;
    }
    else if (array->mode == Array_Value)
    {
        u8* dest = (u8*)(array->data) + (array->data_size * index);
        memcpy(dest, data, array->data_size);
    }
}

void array_clear(Array *array)
{
    if (array == NULL)
    {
        return;
    }

    memset(array->data, 0, element_size(array) * array->length);
    array->length = 0;
}

b8 array_pop(Array* array, void* out)
{
    if (array == NULL || array->length == 0)
    {
        return false;
    }

    b8 popped = false;
    u32 element_size = element_size(array);
    u8* location = (u8*)(array->data) + (array->length - 1) * element_size;
    if (out != NULL)
    {
        popped = true;
        if (array->mode == Array_Reference)
        {
            *(void**)out = ((void**)(array->data))[array->length - 1];
        }
        else if (array->mode == Array_Value)
        {
            memcpy(out, location, array->data_size);
        }
    }

    memset(location, 0, element_size);
    array->length--;
    return popped;
}

void array_remove(Array* array, const u64 index, void* out)
{
    if (array == NULL || index >= array->length)
    {
        return;
    }

    u32 element_size = element_size(array);
    if (out != NULL)
    {
        if (array->mode == Array_Reference)
        {
            *(void**)out = ((void**)(array->data))[index];
        }
        else if (array->mode == Array_Value)
        {
            u8* location = (u8*)(array->data) + index * element_size;
            memcpy(out, location, array->data_size);
        }
    }

    b8* data = (b8*)(array->data);
    u64 move_amount = (array->length - index - 1) * element_size;
    void* dest = data + element_size * index;
    void* start = data + element_size * (index + 1);
    memmove(dest, start, move_amount);
    memset(data + (array->length - 1) * element_size, 0, element_size);
    array->length--;
}

void array_swap_remove(Array* array, const u64 index, void* out)
{
    if (array == NULL || index >= array->length)
    {
        return;
    }

    u32 element_size = element_size(array);
    u8* location = (u8*)(array->data) + index * element_size;
    if (out != NULL)
    {
        if (array->mode == Array_Reference)
        {
            *(void**)out = ((void**)(array->data))[index];

        }
        else if (array->mode == Array_Value)
        {
            memcpy(out, location, array->data_size);
        }
    }

    void* end = (b8*)(array->data) + (array->length - 1) * element_size;
    memcpy(location, end, element_size);
    memset(end, 0, element_size);
    array->length--;
}

void* array_get(Array* array, const u64 index)
{
    if (array == NULL || index >= array->length)
    {
        return NULL;
    }

    if (array->mode == Array_Reference)
    {
        return ((void**)(array->data))[index];
    }
    else if (array->mode == Array_Value)
    {
        return (u8*)(array->data) + index * array->data_size;
    }

    // this branch should never occur unless I add a new mode but forget to fix up array functions
    return NULL;
}

void* array_back(Array* array)
{
    return array_get(array, array->length - 1);
}

void* array_front(Array* array)
{
    return array_get(array, 0);
}

b8 array_contains(Array* array, const void* data)
{
    return array_index_of(array, data) != (u64)(-1);
}

u64 array_index_of(Array* array, const void* data)
{
    if (array == NULL || data == NULL)
    {
        return -1;
    }

    if (array->mode == Array_Reference)
    {
        for (u64 i = 0; i < array->length; i++)
        {
            if (((void**)(array->data))[i] == data)
            {
                return i;
            }
        }
    }
    else if (array->mode == Array_Value)
    {
        u8* arr = (u8*)(array->data);

        for (u64 i = 0; i < array->length; i++)
        {
            if (memcmp(arr + i * array->data_size, data, array->data_size) == 0)
            {
                return i;
            }
        }
    }

    return -1;
}

void array_reserve(Array* array, u64 capacity)
{
    if (array == NULL || capacity <= array->capacity)
    {
        return;
    }
    u64 element_size = element_size(array);
    array->data = freelist_realloc(array->heap, array->data, array->capacity * element_size, capacity * element_size, array->data_alignment, MINT_ALLOCATION_ZERO);
    array->capacity = capacity;
}
