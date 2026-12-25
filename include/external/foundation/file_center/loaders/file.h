#pragma once
#include"data_structures/string.h"

void* fc_make_file(String_View* key, void* user);
void fc_file_destroy(void* ptr, b8 retain_pointer, b8 retain_resources);
