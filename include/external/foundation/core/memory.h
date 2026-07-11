#pragma once
#include<stdalign.h>

// These will break if core/types.h is not included (u64 undefined)

#define KB(x) ((u64)(x)*(1<<10))
#define MB(x) ((u64)(x)*(1<<20))
#define GB(x) ((u64)(x)*(1<<30))

#define ALIGN_UP(n, a) (((u64)(n) + ((u64)(a) - 1)) & ~((u64)(a) - 1))
#define ALIGN_DOWN(n, a) ((u64)(n) & ~((u64)(a) - 1))

typedef enum {
    MINT_ALLOCATION_NONE=0,
    MINT_ALLOCATION_ZERO= 1 << 0, // Means that the allocation will be returned with zerod out memory 
} Mint_Allocation_Flags;
