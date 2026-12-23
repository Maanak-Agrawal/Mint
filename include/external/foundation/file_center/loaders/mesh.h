#pragma once
#include"data_structures/string.h"

void* fc_make_mesh(String_View* key, void* user);
void fc_mesh_destroy(void* ptr, b8 retain_pointer, b8 retain_resources);
