#pragma once
#include"data_structures/string.h"

void* fc_make_image(String_View* key, void* user);
void fc_image_destroy(void* ptr, b8 retain_pointer, b8 retain_resources);
