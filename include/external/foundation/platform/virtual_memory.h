#pragma once
#include"core/types.h"

/*
 *  Contiguous virtual-memory region from vm_reserve().
 *  data is the base address; size is the reserved byte length.
 *  On failure: data == NULL and size == 0.
 */
typedef struct {
    void* data;
    u64 size;
} VM_Block;

/*
 *  Reserves size bytes of address space without committing physical pages.
 *  Accessing the region before vm_commit() is undefined (typically faults).
 *  On failure returns { NULL, 0 }.
 *  ptr/size passed to later commit/decommit/release should match this block
 *  (page-aligned extents within it).
 */
VM_Block vm_reserve(u64 size);

/*
 *  Commits [ptr, ptr+size) so it is readable and writable.
 *  Region must lie within a prior vm_reserve(); prefer page-aligned ptr/size.
 *  Returns true on success, false on failure.
 */
b8 vm_commit(void* ptr, u64 size);

/*
 *  Decommits [ptr, ptr+size) — pages become inaccessible again (still reserved).
 *  Returns true on success, false on failure.
 */
b8 vm_decommit(void* ptr, u64 size);

/*
 *  Releases a previously reserved block (entire mmap/VirtualAlloc region).
 *  No-op if ptr is NULL or size is 0. Errors are not reported.
 *  size/base must match the original vm_reserve().
 */
void vm_release(void* ptr, u64 size);

/*
 *  OS memory page size in bytes (e.g. 4096 or 16384).
 *  Used as the commit chunk size by allocators.
 */
u64 vm_page_size();

/*
 *  OS allocation granularity in bytes.
 *  On macOS this equals vm_page_size(); other OSes may differ.
 */
u64 vm_granularity();
