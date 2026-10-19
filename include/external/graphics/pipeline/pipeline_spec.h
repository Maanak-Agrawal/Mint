#pragma once
/*
    Information required by the CPU to efficiently store the Pipelines.
    Just a way for me to easily access this information without having lengthy parameter lists.
 */
#include "data_structures/hashmap.h"
#include "graphics/cpu_storage/batch.h"

typedef u64 PipelineID;
typedef struct
{
    Serialize serializefn;
    hashfn uniform_hasher;
    equalsfn uniform_equals;
    u64 key_size;
    u64 key_align;
    PipelineID id;
} Pipeline_Spec;

Pipeline_Spec pipeline_spec_create(Serialize serializefn, hashfn uniform_hasher, equalsfn uniform_equals, u64 key_size, u64 key_align);
