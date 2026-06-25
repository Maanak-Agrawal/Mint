#pragma once
#include"core/types.h"

// Defines a generic container for allocators using function pointers

typedef void*(*allocate_fn)(void* allocator, u64 size, b8 zerod) ;

typedef struct {
    u8* (allocatefn)
} Generic_Allocator;
