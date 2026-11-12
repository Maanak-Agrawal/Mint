#pragma once
#include "core/types.h"
#include "allocators/freelist.h"
#include <string.h>
#define BUFFER_INITIAL_CAPACITY 8

/*
    Buffers add pointer metadata so that a pointer can be used as a dynamic array.
    Buffers are allocated from a freelist, and can be resized as needed.
    These are intentionally 'unsafe' in the sense that they don't guard against NULL, and dont log.
    Buffers should be used in a context where the user is responsible for safety.
*/


typedef struct
{
    u64 length;
    u64 capacity;
    Freelist* heap;
} Buffer_Meta;

#define BUFFER_GET(b) (((Buffer_Meta*)(b)) - 1)

#define buffer_header_size() (ALIGN_UP(sizeof(u64), alignof(u64)) * 2 + ALIGN_UP(sizeof(Freelist*), alignof(Freelist*)))

#define buffer_create(pointer, allocator) \
    do { \
        Buffer_Meta* _buff = (Buffer_Meta*)freelist_alloc((allocator), sizeof(Buffer_Meta) + sizeof(*(pointer)) * BUFFER_INITIAL_CAPACITY, alignof(Buffer_Meta), MINT_ALLOCATION_ZERO); \
        _buff->length = 0; \
        _buff->capacity = BUFFER_INITIAL_CAPACITY; \
        _buff->heap = (allocator); \
        (pointer) = (void*)(_buff + 1); \
    } while (false)

#define buffer_push(pointer, value) \
    do { \
        Buffer_Meta* _buff = BUFFER_GET(pointer); \
        if (_buff->capacity <= _buff->length) \
        { \
            u64 _old_cap = _buff->capacity; \
            u64 _new_cap = _old_cap * 2; \
            _buff = (Buffer_Meta*)freelist_realloc(_buff->heap, (u8*)_buff, sizeof(Buffer_Meta) + _old_cap * sizeof(*(pointer)), sizeof(Buffer_Meta) + _new_cap * sizeof(*(pointer)), alignof(Buffer_Meta), MINT_ALLOCATION_NONE); \
            _buff->capacity = _new_cap; \
            (pointer) = (void*)(_buff + 1); \
        } \
        (pointer)[_buff->length++] = (value); \
    } while (false)

#define buffer_push_bytes(pointer, bytes, size) \
    do { \
        Buffer_Meta* _buff = BUFFER_GET(pointer); \
        while (_buff->capacity < _buff->length + (size)) \
        { \
            u64 _old_cap = _buff->capacity; \
            u64 _new_cap = _old_cap * 2; \
            _buff = (Buffer_Meta*)freelist_realloc(_buff->heap, (u8*)_buff, sizeof(Buffer_Meta) + _old_cap * sizeof(*(pointer)), sizeof(Buffer_Meta) + _new_cap * sizeof(*(pointer)), alignof(Buffer_Meta), MINT_ALLOCATION_NONE); \
            _buff->capacity = _new_cap; \
            (pointer) = (void*)(_buff + 1); \
        } \
        memcpy((u8*)(pointer) + _buff->length, (bytes), (size)); \
        _buff->length += (size); \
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

// Zeros out reserved memory (no reason not to)
#define buffer_reserve(pointer, new_capacity) \
    do { \
        Buffer_Meta* _buff = BUFFER_GET(pointer); \
        if (_buff->capacity < (new_capacity)) \
        { \
            u64 _old_size = sizeof(Buffer_Meta) + sizeof(*(pointer)) * _buff->capacity; \
            u64 _new_size = sizeof(Buffer_Meta) + sizeof(*(pointer)) * (new_capacity); \
            _buff = (Buffer_Meta*)freelist_realloc(_buff->heap, (u8*)_buff, _old_size, _new_size, alignof(Buffer_Meta), MINT_ALLOCATION_ZERO); \
            _buff->capacity = (new_capacity); \
            (pointer) = (void*)(_buff + 1); \
        } \
    } while (false)

#define buffer_contains(pointer, value) \
    ({ \
        b8 _found = false; \
        for (u64 _i = 0; _i < buffer_length(pointer); _i++) \
        { \
            if ((pointer)[_i] == (value)) \
            { \
                _found = true; \
                break; \
            } \
        } \
        _found; \
    })

#define buffer_length(pointer) (BUFFER_GET(pointer)->length)
#define buffer_capacity(pointer) (BUFFER_GET(pointer)->capacity)
#define buffer_clear(pointer) BUFFER_GET(pointer)->length = 0
#define buffer2d_clear(pointer) \
    do { \
        Buffer_Meta* _buff = BUFFER_GET(pointer); \
        for (u64 _i = 0; _i < _buff->length; _i++) \
            buffer_clear((pointer)[_i]); \
        buffer_clear(pointer); \
    } while (false) 

#define buffer_destroy(pointer) \
    do { \
        Buffer_Meta* _buff = BUFFER_GET(pointer); \
        freelist_free(_buff->heap, (u8*)_buff); \
        (pointer) = NULL; \
    } while (false)

#define buffer2d_destroy(buffer) \
    do { \
        Buffer_Meta* _meta = BUFFER_GET(buffer); \
        for (u64 _i = 0; _i < _meta->length; _i++) \
            buffer_destroy((buffer)[_i]); \
        buffer_destroy(buffer); \
    } while (false)

