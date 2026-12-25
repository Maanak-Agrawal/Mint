#pragma once
#include"data_structures/string.h"

typedef struct
{
    b8 force_fresh;
} FC_Config_Loader;

void* fc_make_config(String_View* key, void* user);
void fc_config_destroy(void* ptr, b8 retain_pointer, b8 retain_resources);
