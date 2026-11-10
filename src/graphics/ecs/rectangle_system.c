#include"graphics/ecs/rectangle_system.h"
#include "ECS/entity.h"
#include "allocators/arena.h"
#include "core/logger.h"
#include "core/memory.h"
#include "core/memory_context.h"
#include "core/types.h"
#include "graphics/graphics.h"
#include "ECS/components/rectangle.h"
#include "ECS/components/transform.h"
#include "ECS/entity_registry.h"
#include "ECS/view.h"
#include "graphics/components/rectangle_drawable.h"
#include "graphics/pipeline/shape/instance.h"
#include "job/job.h"
#include "job/worker_pool.h"
#include "math/geometry/rectangle.h"
#include "ECS/log.h"

#define RENDERS_PER_JOB 2500

typedef struct
{
    u64 start;
    u64 end;
    Entity* entities;
} Job_Data;

static Mint_Components no_u_required_components[] = {
    Mint_Transform, Mint_Rectangle_Drawable, Mint_Rectangle
};

static Mint_Components required_components[] = {
    Mint_Transform, Mint_Rectangle_Drawable, Mint_Rectangle,

    Mint_Rectangle_Uniform
};

Rectangle_Graphics_System rectangle_system_create()
{
    ECS_TRACE("Creating rectangle graphics system!");
    return (Rectangle_Graphics_System){
        .rectangles = mint_ECS_view(no_u_required_components, 3),
        .u_rectangles = mint_ECS_view(required_components, 4)
    };
}

void job_fn(void* param)
{
    Job_Data* data = (Job_Data*)(param);
    for (u64 i = data->start; i < data->end; i++)
    {
        Entity e = data->entities[i];
        Transform_Component* transform = MINT_COMPONENT(e, Transform);
        Rectangle_Component* rectangle = MINT_COMPONENT(e, Rectangle);
        Rectangle_Drawable_Component* drawable = MINT_COMPONENT(e, Rectangle_Drawable);

        // Squash data into backend geometry + graphics:
        Rectangle_Geometry rect = RECT(vec2_add(transform->pos, rectangle->offset), rectangle->size);
        Shape2D_Render instance = shape2D_render_create(drawable->depth, SHAPE2D_RECTANGLE, &rect, drawable->color, transform->rotation);
        if (drawable->outline_thickness > 0.0f)
        {
            mint_draw_outlined_rectangle(instance, drawable->outline_thickness);
        }
        else
        {
            mint_draw_rectangle(instance);
        }
    }
}

void rectangle_system_render(Rectangle_Graphics_System* system)
{
    u64 mark = memory_context.scratch_arena->pos;

    Mint_View* cur = &system->rectangles;
    mint_view_index(cur);
    u64 theoretical_size = mint_view_length(cur);
    Entity* entities = arallocate_n(memory_context.scratch_arena, Entity, theoretical_size, MINT_ALLOCATION_ZERO);
    u64 true_size = 0;
    while (true_size < theoretical_size)
    {
        Entity e = mint_view_next(cur);
        if (e == (u64)(-1))
        {
            break;
        }
        entities[true_size++] = e;
    }

    // conceptually same code for uniformed data. we just add in uniform data to the final draw call and we squash the same way

    u64 n_jobs = (true_size + RENDERS_PER_JOB - 1) / RENDERS_PER_JOB;
    for (u64 i = 0; i < n_jobs; i++)
    {
            u64 start = RENDERS_PER_JOB * i;
            u64 end = start + RENDERS_PER_JOB;
            end = (end < true_size) ? end : true_size;
            Job_Data* data = (Job_Data*)(arena_alloc(memory_context.scratch_arena, sizeof(Job_Data), alignof(Job_Data), MINT_ALLOCATION_ZERO));
            *data = (Job_Data){start, end, entities};
            Mint_Job job = mint_job_create(job_fn, data, false);
            mint_worker_pool_submit(job, 0);
    }

    mint_worker_pool_wait();
    arena_popto(memory_context.scratch_arena, mark);
}

