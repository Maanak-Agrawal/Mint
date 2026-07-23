#pragma once
#include"data_structures/string.h"
#include"file_center/file_center.h"

// Hot reload features are very slow because they need to call OS functions for each swappable file. FPS Drops will most certainly happen when using this; so be careful.

void hotswap_register(String_View* path, Asset_Type type);

void hotswap_register_shader(String_View *vertex_path, String_View *fragment_path);

void hotswap_check();

