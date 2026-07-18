#include"file_center/file_center.h"
#include "core/logger.h"
#include"data_structures/array.h"
#include"data_structures/hashmap.h"
#include "data_structures/string.h"

struct File_Center
{
    // String -> resource type (void*) (reference mode)
    Hashmap resources;
    // void* array (reference mode)
    Array* all_resources;
};

static File_Center file_center;
File_Center* fc;

void file_center_init()
{
    ENGINE_INFO("Initializing File Center");

    file_center = (File_Center){
        .resources = hmap_create(String_View, void*, Hashmap_Referenced, hash_string_view, NULL),
        .all_resources = arr_create_reserve(void*, Array_Reference, 32)
    };
    fc = &file_center;
    ENGINE_INFO("Finished Initialization of File Center");
}



