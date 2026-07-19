#include"file_center/loaders/config.h"
#include"file_center/file_center.h"
#include"file_center/config.h"
#include"file_center/log.h"
#include"core/memory_context.h"
#include"allocators/generic_allocator.h"

void* fc_make_config(String_View* key, void* user)
{
    (void)user;

    Mint_File_Handle* source = fc_file_load(key->chars, FILE_READ);
    if (source == NULL)
    {
        FILE_CENTER_ERROR("fc_config_load: failed to open source for '%c'", key->chars);
        return NULL;
    }

    Config_Code code;
    Generic_Allocator heap = memory_context.persistent_heap_generic;
    Config* config = config_load(*source, &heap, &code);
    if (config == NULL)
    {
        FILE_CENTER_ERROR("fc_config_load: failed to load config '%c' (code %i)", key->chars, (i64)code);
        return NULL;
    }
    return config;
}

void fc_config_destroy(void* ptr)
{
    FILE_CENTER_TRACE("fc_config_destroy: config=%p", ptr);
    config_destroy((Config*)ptr);
}
