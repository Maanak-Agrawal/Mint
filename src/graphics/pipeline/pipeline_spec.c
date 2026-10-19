#include "graphics/pipeline/pipeline_spec.h"

static PipelineID __impl_pipeline_id__ = 0;

Pipeline_Spec pipeline_spec_create(Serialize serializefn, hashfn uniform_hasher, equalsfn uniform_equals, u64 key_size, u64 key_align)
{
    return (Pipeline_Spec){
        .serializefn = serializefn,
        .uniform_hasher = uniform_hasher,
        .uniform_equals = uniform_equals,
        .key_size = key_size,
        .key_align = key_align,
        .id = __impl_pipeline_id__++
    };
}
