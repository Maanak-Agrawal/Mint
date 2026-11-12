#pragma once
#include "graphics/pipeline/pipeline_spec.h"
#include "data_structures/hashmap.h"
typedef struct Mint_Graphics_CPU_Storage_Registry Mint_Graphics_CPU_Storage_Registry;


Mint_Graphics_CPU_Storage_Registry* mint_graphics_cpu_storage_registry_create();
void mint_graphics_cpu_storage_registry_destroy(Mint_Graphics_CPU_Storage_Registry* registry);

// Assumes that worker threads arent actively writing into the storage. Jobs should be complete before this is called. Returned data is a buffer that must be destroyed via "buffer_destroy(...)"
Hashmap** mint_graphics_cpu_storage_registry_get_batches(Mint_Graphics_CPU_Storage_Registry* registry, Pipeline_Spec pipeline);
void mint_graphics_cpu_storage_clear(Mint_Graphics_CPU_Storage_Registry* registry);
