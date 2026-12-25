#include"file_center/loaders/config.h"
#include"file_center/file_center.h"
#include"file_center/config.h"
#include"file_center/log.h"
#include"core/memory_context.h"
#include"allocators/generic_allocator.h"
#include "platform/file.h"

void* fc_make_config(String_View* key, void* user)
{
    (void)(user);
    if (key == NULL || key->chars == NULL)
    {
        return NULL;
    }
    Mint_File_Handle* source = fc_file_load(key->chars, FILE_READ);
    if (source == NULL)
    {
        return NULL;
    }

    Config_Code code;
    Generic_Allocator heap = memory_context.persistent_heap_generic;
    Config* config = config_load(*source, &heap, &code);

    if (config == NULL)
    {
        return NULL;
    }

    return config;
}

void fc_config_destroy(void* ptr, b8 retain_pointer, b8 retain_resources)
{
    FILE_CENTER_TRACE("fc_config_destroy: retain_pointer=%u retain_resources=%u config=%p", retain_pointer, retain_resources, ptr);
    config_destroy((Config*)ptr, retain_pointer, retain_resources);
}
