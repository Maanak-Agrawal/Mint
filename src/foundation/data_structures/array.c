#include"data_structures/array.h"
#include"allocators/freelist.h"
#include"core/logger.h"
#include"core/memory.h"
#include<string.h>

#define capacity_multiplier 2
#define element_size(arr) (arr->mode == Array_Reference ? sizeof(void*) : arr->data_size)

static const char* array_mode_str(Array_Mode mode)
{
    switch (mode)
    {
        case Array_Value: return "Value";
        case Array_Reference: return "Reference";
        default: return "Unknown";
    }
}

Array* array_create(Freelist* heap, const Array_Mode mode, const u64 data_size, const u64 data_alignment, const u64 capacity)
{
    DATASTRUCTURE_TRACE(
        "Creating array on heap %p\n"
        "\tMode: %c\n"
        "\tData size: %u\n"
        "\tData alignment: %u\n"
        "\tInitial capacity: %u",
        heap, array_mode_str(mode), data_size, data_alignment, capacity
    );

    Array* arr = flallocate(heap, Array, MINT_ALLOCATION_NONE);
    if (arr == NULL)
    {
        DATASTRUCTURE_ERROR("Failed to allocate Array header on heap %p", heap);
        return NULL;
    }

    arr->data_alignment = data_alignment;
    arr->data_size = data_size;
    arr->heap = heap;
    arr->mode = mode;
    arr->capacity = capacity;
    arr->length = 0;
    u64 elem_size = element_size(arr);
    arr->data = freelist_alloc(heap, capacity * elem_size, data_alignment, MINT_ALLOCATION_ZERO);
    if (arr->data == NULL)
    {
        DATASTRUCTURE_ERROR(
            "Array %p failed to allocate data buffer (%u elements, %u bytes each)",
            arr, capacity, elem_size
        );
        freelist_free(heap, (u8*)arr);
        return NULL;
    }

    DATASTRUCTURE_TRACE(
        "Array %p initialized\n"
        "\tData buffer at %p\n"
        "\tCapacity: %u\n"
        "\tLength: %u",
        arr, arr->data, arr->capacity, arr->length
    );

    return arr;
}

void array_destroy(Array* array)
{
    if (array == NULL)
    {
        DATASTRUCTURE_WARNING("array_destroy called with NULL array");
        return;
    }

    DATASTRUCTURE_TRACE(
        "Destroying array %p\n"
        "\tData buffer at %p\n"
        "\tLength: %u\n"
        "\tCapacity: %u",
        array, array->data, array->length, array->capacity
    );

    Freelist* heap = array->heap;
    array_clear(array);
    freelist_free(heap, (u8*)array->data);
    freelist_free(heap, (u8*)array);
}

void array_push(Array* array, const void* data)
{
    if (array == NULL || data == NULL)
    {
        DATASTRUCTURE_ERROR(
            "array_push failed: array=%p data=%p",
            array, data
        );
        return;
    }

    if (array->length >= array->capacity)
    {
        u64 old_capacity = array->capacity;
        u64 new_capacity = old_capacity * capacity_multiplier;
        u64 elem_size = element_size(array);
        void* old_data = array->data;
        array->data = freelist_realloc(array->heap, array->data, old_capacity * elem_size, new_capacity * elem_size, array->data_alignment, MINT_ALLOCATION_ZERO);
        if (array->data == NULL)
        {
            DATASTRUCTURE_ERROR(
                "Array %p failed to grow from capacity %u to %u during push",
                array, old_capacity, new_capacity
            );
            return;
        }

        array->capacity = new_capacity;
        DATASTRUCTURE_TRACE(
            "Array %p grew from capacity %u to %u during push\n"
            "\tData reallocated %p -> %p",
            array, old_capacity, new_capacity, old_data, array->data
        );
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

void array_push_bytes(Array* array, const void* data, const u64 size)
{
    if (array == NULL || data == NULL || array->mode == Array_Reference ||array->data_size != 1)
    {
        return;
    }

    if (array->length + size > array->capacity)
    {
        u64 old_capacity = array->capacity;
        u64 new_capacity = old_capacity * capacity_multiplier;
        u64 elem_size = element_size(array);
        void* old_data = array->data;
        array->data = freelist_realloc(array->heap, array->data, old_capacity * elem_size, new_capacity * elem_size, array->data_alignment, MINT_ALLOCATION_ZERO);
        if (array->data == NULL)
        {
            DATASTRUCTURE_ERROR(
                "Array %p failed to grow from capacity %u to %u during push",
                array, old_capacity, new_capacity
            );
            return;
        }

        array->capacity = new_capacity;
        DATASTRUCTURE_TRACE(
            "Array %p grew from capacity %u to %u during push\n"
            "\tData reallocated %p -> %p",
            array, old_capacity, new_capacity, old_data, array->data
        );
    }

    memcpy((u8*)array->data + array->length * array->data_size, data, size);
    array->length += size;
}

void array_insert(Array* array, const void* data, const u64 index)
{
    if (array == NULL || data == NULL || index > array->length)
    {
        DATASTRUCTURE_ERROR(
            "array_insert failed: array=%p data=%p index=%u length=%u",
            array, data, index, array != NULL ? array->length : 0
        );
        return;
    }

    if (array->length >= array->capacity)
    {
        u64 old_capacity = array->capacity;
        u64 new_capacity = old_capacity * capacity_multiplier;
        u64 elem_size = element_size(array);
        void* old_data = array->data;
        array->data = freelist_realloc(array->heap, array->data, old_capacity * elem_size, new_capacity * elem_size, array->data_alignment, MINT_ALLOCATION_ZERO);
        if (array->data == NULL)
        {
            DATASTRUCTURE_ERROR(
                "Array %p failed to grow from capacity %u to %u during insert",
                array, old_capacity, new_capacity
            );
            return;
        }

        array->capacity = new_capacity;
        DATASTRUCTURE_TRACE(
            "Array %p grew from capacity %u to %u during insert\n"
            "\tData reallocated %p -> %p",
            array, old_capacity, new_capacity, old_data, array->data
        );
    }

    u8* arr_data = (u8*)(array->data);
    u64 elem_size = element_size(array);
    u64 size = ((array->length - index) * elem_size); 
    void* start = arr_data + index * elem_size;
    void* to = arr_data + (index + 1) * elem_size;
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
        DATASTRUCTURE_ERROR(
            "array_set failed: array=%p data=%p index=%u length=%u",
            array, data, index, array != NULL ? array->length : 0
        );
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
        DATASTRUCTURE_WARNING("array_clear called with NULL array");
        return;
    }

    u64 cleared_length = array->length;
    memset(array->data, 0, element_size(array) * array->length);
    array->length = 0;

    DATASTRUCTURE_TRACE(
        "Array %p cleared %u elements (length now 0, capacity %u)",
        array, cleared_length, array->capacity
    );
}

b8 array_pop(Array* array, void* out)
{
    if (array == NULL || array->length == 0)
    {
        DATASTRUCTURE_ERROR(
            "array_pop failed: array=%p length=%u",
            array, array != NULL ? array->length : 0
        );
        return false;
    }

    b8 popped = false;
    u64 elem_size = element_size(array);
    u8* location = (u8*)(array->data) + (array->length - 1) * elem_size;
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

    memset(location, 0, elem_size);
    array->length--;
    return popped;
}

void array_remove(Array* array, const u64 index, void* out)
{
    if (array == NULL || index >= array->length)
    {
        DATASTRUCTURE_ERROR(
            "array_remove failed: array=%p index=%u length=%u",
            array, index, array != NULL ? array->length : 0
        );
        return;
    }

    u64 elem_size = element_size(array);
    if (out != NULL)
    {
        if (array->mode == Array_Reference)
        {
            *(void**)out = ((void**)(array->data))[index];
        }
        else if (array->mode == Array_Value)
        {
            u8* location = (u8*)(array->data) + index * elem_size;
            memcpy(out, location, array->data_size);
        }
    }

    u8* data = (u8*)(array->data);
    u64 move_amount = (array->length - index - 1) * elem_size;
    void* dest = data + elem_size * index;
    void* start = data + elem_size * (index + 1);
    memmove(dest, start, move_amount);
    memset(data + (array->length - 1) * elem_size, 0, elem_size);
    array->length--;
}

void array_swap_remove(Array* array, const u64 index, void* out)
{
    if (array == NULL || index >= array->length)
    {
        DATASTRUCTURE_ERROR(
            "array_swap_remove failed: array=%p index=%u length=%u",
            array, index, array != NULL ? array->length : 0
        );
        return;
    }

    u64 elem_size = element_size(array);
    u8* location = (u8*)(array->data) + index * elem_size;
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

    void* end = (u8*)(array->data) + (array->length - 1) * elem_size;
    memcpy(location, end, elem_size);
    memset(end, 0, elem_size);
    array->length--;
}

void* array_get(Array* array, const u64 index)
{
    if (array == NULL || index >= array->length)
    {
        DATASTRUCTURE_ERROR(
            "array_get failed: array=%p index=%u length=%u",
            array, index, array != NULL ? array->length : 0
        );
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
        DATASTRUCTURE_ERROR("array_index_of failed: array=%p data=%p", array, data);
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
    if (array == NULL)
    {
        DATASTRUCTURE_WARNING("array_reserve called with NULL array");
        return;
    }

    if (capacity <= array->capacity)
    {
        return;
    }

    u64 old_capacity = array->capacity;
    u64 elem_size = element_size(array);
    void* old_data = array->data;
    array->data = freelist_realloc(array->heap, array->data, old_capacity * elem_size, capacity * elem_size, array->data_alignment, MINT_ALLOCATION_ZERO);
    if (array->data == NULL)
    {
        DATASTRUCTURE_ERROR(
            "Array %p failed to reserve capacity %u (was %u)",
            array, capacity, old_capacity
        );
        return;
    }

    array->capacity = capacity;
    DATASTRUCTURE_TRACE(
        "Array %p reserved capacity %u -> %u\n"
        "\tData reallocated %p -> %p",
        array, old_capacity, capacity, old_data, array->data
    );
}
