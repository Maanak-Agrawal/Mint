#include"file_center/loaders/file.h"
#include"file_center/log.h"
#include"core/memory.h"
#include"core/memory_context.h"
#include"allocators/freelist.h"
#include"platform/file.h"
#include<stdint.h>

void* fc_make_file(String_View* key, void* user)
{
    File_Mode mode = (File_Mode)(uintptr_t)user;

    Mint_File_Handle opened = file_open(key->chars, mode);
    FILE_CENTER_ASSERT(opened.valid, "fc_file_load: failed to open '%c'", key->chars);

    Mint_File_Handle* handle = flallocate(memory_context.persistent_heap, Mint_File_Handle, MINT_ALLOCATION_NONE);
    FILE_CENTER_ASSERT(handle != NULL, "fc_file_load: failed to allocate Mint_File_Handle");

    *handle = opened;
    FILE_CENTER_TRACE("fc_make_file: opened '%c' mode=%i", key->chars, (i64)mode);
    return handle;
}

void fc_file_destroy(void* ptr, b8 retain_pointer, b8 retain_resources)
{
    Mint_File_Handle* handle = (Mint_File_Handle*)ptr;
    if (handle == NULL)
    {
        return;
    }
    FILE_CENTER_TRACE("fc_file_destroy: retain_pointer=%u retain_resources=%u handle=%p os=%u mode=%i", retain_pointer, retain_resources, handle, handle->handle, (i64)handle->mode);
    if (!retain_resources)
    {
        file_close(handle);
    }
    if (!retain_pointer)
    {
        freelist_free(memory_context.persistent_heap, (b8*)handle);
    }
}
