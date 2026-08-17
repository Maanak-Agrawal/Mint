#pragma once
#include "core/types.h"
#include "allocators/freelist.h"
#include <string.h>
#define BUFFER_INITIAL_CAPACITY 8

typedef struct
{
    u64 length;
    u64 capacity;
    Freelist* heap;
} Buffer_Meta;

#define BUFFER_GET(b) (((Buffer_Meta*)(b)) - 1)

#define buffer_create(pointer, allocator) \
    do { \
        Buffer_Meta* _buff = freelist_alloc((allocator), sizeof(Buffer_Meta) + sizeof(*(pointer)) * BUFFER_INITIAL_CAPACITY, alignof(Buffer_Meta), MINT_ALLOCATION_ZERO); \
        _buff->length = 0; \
        _buff->capacity = BUFFER_INITIAL_CAPACITY; \
        _buff->heap = (allocator); \
        *(pointer) = (void*)(_buff + 1); \
    } while (false)

#define buffer_push(pointer, value) \
    do { \
        Buffer_Meta* _buff = BUFFER_GET(pointer); \
        if (_buff->capacity <= _buff->length) \
        { \
            u64 _old_cap = _buff->capacity; \
            u64 _new_cap = _old_cap * 2; \
            _buff = freelist_realloc(_buff->heap, _buff, sizeof(Buffer_Meta) + _old_cap * sizeof(*(pointer)), sizeof(Buffer_Meta) + _new_cap * sizeof(*(pointer)), alignof(Buffer_Meta), MINT_ALLOCATION_NONE); \
            _buff->capacity = _new_cap; \
            (pointer) = (void*)(_buff + 1); \
        } \
        (pointer)[_buff->length++] = (value); \
    } while (false)

#define buffer_remove(pointer, index) \
    do { \
        Buffer_Meta* _buff = BUFFER_GET(pointer); \
        u64 _index = (index); \
        if (_index < _buff->length) \
        { \
            memmove(&(pointer)[_index], &(pointer)[_index + 1], (_buff->length - _index - 1) * sizeof(*(pointer))); \
            _buff->length--; \
        } \
    } while (false)

#define buffer_length(pointer) (BUFFER_GET(pointer)->length)
#define buffer_capacity(pointer) (BUFFER_GET(pointer)->capacity)
#define buffer_clear(pointer) BUFFER_GET(pointer)->length = 0; \

#define buffer_destroy(pointer) \
    do { \
        Buffer_Meta* _buff = BUFFER_GET(pointer); \
        freelist_free(_buff->heap, _buff); \
        (pointer) = NULL; \
    } while (false)