/*
    Information required by the CPU to efficiently store the Pipelines.
    Just a way for me to easily access this information without having lengthy parameter names.
 */


#pragma once
#include "graphics/cpu_storage/cpu_batch.h"
#include "data_structures/hashmap.h"

typedef u64 PipelineID;
static PipelineID __impl_pipeline_id__ = 0;

typedef struct
{
    Serialize serializefn;
    u64 key_size;
    u64 key_align;
    u64 elem_size;
    u64 elem_align;
    PipelineID id;
} Pipeline_Spec;

static inline Pipeline_Spec pipeline_spec_create(Serialize serializefn, u64 key_size, u64 key_align, u64 elem_size, u64 elem_align)
{
    return (Pipeline_Spec){
        .serializefn = serializefn,
        .key_size = key_size,
        .key_align = key_align,
        .elem_size = elem_size,
        .elem_align = elem_align,
        .id = __impl_pipeline_id__++;
    };
}
