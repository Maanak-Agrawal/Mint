#include"platform/virtual_memory.h"
#include<sys/mman.h>
#include<unistd.h>


VM_Block vm_reserve(u64 size)
{
    VM_Block block = {0};
    void* data = mmap(
        NULL, // Get memory from anywhere
        size, // how much we want
        PROT_NONE, // touching reserved (but not committed) memory crashes 
        MAP_PRIVATE | MAP_ANON, // Memory belongs to only Mint processes and is not file backed
        -1, // ignored
        0
    );
    if (data == MAP_FAILED)
    {
        block.data = NULL;
        block.size = 0;
        return block;
    }
    block.size = size;
    block.data = data;
    return block;
}

b8 vm_commit(void* ptr, u64 size)
{
    return mprotect(
        ptr,
        size,
        PROT_READ | PROT_WRITE
    ) == 0;
}

b8 vm_decommit(void* ptr, u64 size)
{
    return mprotect(
        ptr,
        size,
        PROT_NONE 
    ) == 0;
}

void vm_release(void* ptr, u64 size)
{
    if (ptr == NULL || size == 0)
    {
        return;
    }
    munmap(ptr, size);
}

u64 vm_page_size()
{
    return (u64)(getpagesize());
}

u64 vm_granularity()
{
    return (u64)(getpagesize());
}
