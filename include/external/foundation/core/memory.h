#pragma once
#include<stdalign.h>

/*
 *  Size / alignment helpers and allocation flags.
 *  Requires core/types.h (or any prior include that defines u64).
 */

/*
 *  Byte-size helpers: KB/MB/GB expand to (u64)(x) shifted by 10/20/30.
 */
#define KB(x) ((u64)(x)*(1<<10))
#define MB(x) ((u64)(x)*(1<<20))
#define GB(x) ((u64)(x)*(1<<30))

/*
 *  Round n up/down to alignment a. a must be a power of two.
 */
#define ALIGN_UP(n, a) (((u64)(n) + ((u64)(a) - 1)) & ~((u64)(a) - 1))
#define ALIGN_DOWN(n, a) ((u64)(n) & ~((u64)(a) - 1))

/*
 *  Flags for arena / freelist / generic allocators.
 *  MINT_ALLOCATION_ZERO zeroes the returned memory before use.
 */
typedef enum {
    MINT_ALLOCATION_NONE=0,
    MINT_ALLOCATION_ZERO= 1 << 0, // Means that the allocation will be returned with zerod out memory 
} Mint_Allocation_Flags;
