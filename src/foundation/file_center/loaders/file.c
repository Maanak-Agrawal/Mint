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
    if (!opened.valid)
    {
        FILE_CENTER_ERROR("fc_file_load: failed to open '%c'", key->chars);
        return NULL;
    }

    Mint_File_Handle* handle = flallocate(memory_context.persistent_heap, Mint_File_Handle, MINT_ALLOCATION_NONE);
    if (handle == NULL)
    {
        FILE_CENTER_ERROR("fc_file_load: failed to allocate Mint_File_Handle");
        file_close(&opened);
        return NULL;
    }

    *handle = opened;
    FILE_CENTER_TRACE("fc_make_file: opened '%c' mode=%i", key->chars, (i64)mode);
    return handle;
}

void fc_file_destroy(void* ptr)
{
    Mint_File_Handle* handle = (Mint_File_Handle*)ptr;
    if (handle == NULL)
    {
        return;
    }
    FILE_CENTER_TRACE("fc_file_destroy: handle=%p os=%u mode=%i", handle, handle->handle, (i64)handle->mode);
    file_close(handle);
    freelist_free(memory_context.persistent_heap, (b8*)handle);
}
