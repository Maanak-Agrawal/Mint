#pragma once
#include"file_center/file_center.h"
#include"file_center/asset_storage.h"

typedef struct
{
    #ifdef MINT_ENABLE_HOT_RELOAD
        /*  Per-Asset_Type lists of registered handles and their last-seen File_Info.
            Used within hotswap files. Never directly within file_center.c  */
        Array* swappable_files_info[ASSET_TYPE_COUNT];
    #endif

    Asset_Storage resources;

    // These could be refactored into a asset storage array (similar to swappable_files). Not sure if its worth due to calling sight complexity.
    Asset_Storage configs;
    Asset_Storage images;
    Asset_Storage shaders;
    Asset_Storage meshes;
} File_Center;

extern File_Center file_center;

void fc_validate_path(const char* caller, const char* path, const char* label);
String_View* fc_path_key(const char* caller, const char* path);
Array* fc_own_search_dirs(Array* dirs);

