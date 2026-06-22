#pragma once
#include"core/types.h"

typedef struct {
    void* data;
    u64 size;
} VM_Block;

/*
 *  Reserves VM, but does not commit it yet.
 *  The memory 'exists' and is 'owned' by the program; but it hasnt been physically allocated
 */
VM_Block vm_reserve(u64 size);

/*
 *  Makes VM available for usage
 */
b8 vm_commit(void* ptr, u64 size);

/*
 *  'Deallocates' memory on RAM
 */
b8 vm_decommit(void* ptr, u64 size);

/*
 *  Frees VM
 */
void vm_release(void* ptr, u64 size);

/*
 *  Returns OS specific page size
 */
u64 vm_page_size();

/*
 *
 */
u64 vm_granularity();

