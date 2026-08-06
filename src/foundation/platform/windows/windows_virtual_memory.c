#include"platform/virtual_memory.h"
#include<windows.h>

VM_Block vm_reserve(u64 size)
{
    VM_Block block = {0};
    void* data = VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_NOACCESS);
    if (data == NULL)
    {
        return block;
    }

    block.data = data;
    block.size = size;
    return block;
}


b8 vm_commit(void* ptr, u64 size)
{
    return VirtualAlloc(ptr, size, MEM_COMMIT, PAGE_READWRITE) != NULL;
}


b8 vm_decommit(void* ptr, u64 size)
{
    return VirtualFree(ptr, size, MEM_DECOMMIT) != 0;
}


void vm_release(void* ptr, u64 size)
{
    (void)size;
    if (ptr == NULL)
    {
        return;
    }

    VirtualFree(ptr, 0, MEM_RELEASE);
}


u64 vm_page_size()
{
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return (u64)info.dwPageSize;
}


u64 vm_granularity()
{
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return (u64)info.dwAllocationGranularity;
}
