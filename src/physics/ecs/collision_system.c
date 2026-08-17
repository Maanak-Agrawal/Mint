#include"physics/ecs/collision_system.h"
#include "ECS/entity.h"
#include "ECS/entity_registry.h"
#include "ECS/view.h"
#include "ECS/components/transform.h"
#include "ECS/components/rectangle.h"
#include "data_structures/array.h"
#include "data_structures/hashmap.h"
#include "platform/virtual_memory.h"
#include "physics/components/body_type.h"
#include "physics/components/collision.h"

typedef enum
{
    MINT_RECTANGLE,
    MINT_CIRCLE,
    MINT_COLLISION_GEOMETRY_COUNT
} Mint_Collision_Geometry;

typedef struct
{
    Transform_Component* transform;
    Collision_Component* collision;
    Collision_Cell cell;
    Entity entity;
} Component_Body;

static Mint_Components required_components[] = {
    Mint_Transform, Mint_Collision
};

static Collision_Function collision_queries[MINT_COLLISION_GEOMETRY_COUNT][MINT_COLLISION_GEOMETRY_COUNT] = {
    { collision_rect_rect_generic, collision_rect_circle_generic },
    { collision_circle_circle_generic, collision_circle_rect_generic }
};

#define E_ARR(arr) ((Entity*)(arr->data))
#define C_ARR(arr) ((Collision_Result_Queryable*)(arr->data))

u64 collision_cell_hash(void* key)
{
    Collision_Cell* c = key;

    u64 hash = 14695981039346656037ULL;

    hash ^= (u32)c->x;
    hash *= 1099511628211ULL;

    hash ^= (u32)c->y;
    hash *= 1099511628211ULL;

    return hash;
}

b8 collision_cell_equals(void* key1, void* key2)
{
    Collision_Cell* lhs = key1;
    Collision_Cell* rhs = key2;

    return lhs->x == rhs->x &&
           lhs->y == rhs->y;
}

Mint_Collision_Geometry determine_geometry(Entity e)
{
    if (MINT_HAS_COMPONENT(e, Rectangle))
    {
        return MINT_RECTANGLE;
    }
    // in future when i stop being lazy
    // if (MINT_HAS_COMPONENT(e, Circle))
    // {
        // return MINT_RECTANGLE;
    // }
}

Mint_Collision_System mint_collision_system_create()
{
    Mint_Collision_System system = (Mint_Collision_System){
        .view = mint_ECS_view(required_components, 2),
        .freelist = freelist_create(GB(1) / 2, vm_page_size()),
    };

    system.spatial_hash = hmap_create_heap(Collision_Cell, Array*, Hashmap_Referenced, system.freelist, collision_cell_hash, collision_cell_equals);
    system.sparse = arr_create_reserve(Entity, Array_Value, 1024);

    system.dense = arr_create_custom(system.freelist, Collision_Result_Queryable_Array, Array_Value, 128);
    system.entities = arr_create_custom(system.freelist, Entity, Array_Value, 128);
    return system;
}

void mint_collision_system_process(Mint_Collision_System* system)
{
    // clear out the dense and entities:
    array_clear(system->dense);    
    array_clear(system->entities);


    Mint_View* view = &system->view;
    mint_view_index(view);
    Entity e = mint_view_next(view);

    u64 mark = memory_context.scratch_arena->pos;
    Component_Body* bodies = (Component_Body*)(arena_alloc(memory_context.scratch_arena, sizeof(Component_Body) * 1024, alignof(Component_Body), MINT_ALLOCATION_ZERO));
    u64 body_count = 0;
    u64 body_capacity = 1024;

    // Pre-broad; group transforms into spatial hash and grabs/constructs data.
    hashmap_clear(&system->spatial_hash);
    while (e != (u64)(-1))
    {
        Transform_Component* transform = MINT_COMPONENT(e, Transform);
        Body_Type_Component* body_type = MINT_COMPONENT(e, Body_Type);
        Collision_Component* collision = MINT_COMPONENT(e, Collision);
        Collision_Cell cell = (Collision_Cell){ .x = transform->pos.x / MINT_COLLISION_SPATIAL_GRID_SIZE, .y = transform->pos.y / MINT_COLLISION_SPATIAL_GRID_SIZE };
        Mint_Collision_Geometry g; 
        Component_Body body = (Component_Body) { .transform = transform, .collision = collision, .cell = cell, .entity = e};

        // THIS SHOULD ALSO REALLY BE A MANUALLY MANAGED THING. I really dont want to embed memory in a pointer here though, ill take the performance hit, once i abstract (which is BADLY needed here), ill fix this as well. Its literally just using a bare macroing system as opposed to my heavy generic Array abstraction.
        Array* entities = hashmap_get(&system->spatial_hash, &cell);
        if (entities == NULL)
        {
            Array* new = arr_create_custom(system->freelist, u64, Array_Value, 16);
            hashmap_put(&system->spatial_hash, &cell, new, NULL);
            entities = new;
        }

        array_push(entities, &body_count);

        // Abuse single threaded nature; advance stack pointer for temporary allocations. **NOT SAFE WITH THREADING**
        if (body_count >= body_capacity)
        {
            u64 new_capacity = body_capacity * 2;
            arena_alloc(memory_context.scratch_arena, sizeof(Component_Body) * (new_capacity - body_capacity), alignof(Component_Body), MINT_ALLOCATION_ZERO);
            body_capacity = new_capacity;
        }
        bodies[body_count++] = body;
        e = mint_view_next(view);
    }

    u64 cur = 0;
    Hashmap* cells = &system->spatial_hash;
    u64* others = (u64*)(arena_alloc(memory_context.scratch_arena, sizeof(u64) * 128, alignof(u64), MINT_ALLOCATION_ZERO));
    u64 others_count = 0;
    u64 others_capacity = 128;

    while (cur < body_count)
    {
        Component_Body* cur_body = &bodies[cur];
        Transform_Component* cur_transform = cur_body->transform;
        Mint_Collision_Geometry cur_shape = determine_geometry(cur_body->entity);
        Vec2 size;
        void* cur_shape_primitive;

        // In future, wed also grab the actual uh. wed also convert circles -> this (radius, radius)
        switch (cur_shape)
        {
            case MINT_RECTANGLE:
                size = MINT_COMPONENT(cur_body->entity, Rectangle)->size;
                Rectangle_Geometry* r = (Rectangle_Geometry*)arallocate(memory_context.scratch_arena, Rectangle_Geometry, MINT_ALLOCATION_ZERO);
                *r = RECT(cur_transform->pos, size);
                cur_shape_primitive = r;
                break;
        }
        size = vec2_scale(size, 0.5);

        // find out which cells are occupied and grab all the indices in those.
        i64 min_x = (i64)(cur_transform->pos.x - size.x) / MINT_COLLISION_SPATIAL_GRID_SIZE;
        i64 max_x = (i64)(cur_transform->pos.x + size.x) / MINT_COLLISION_SPATIAL_GRID_SIZE;
        i64 min_y = (i64)(cur_transform->pos.y - size.y) / MINT_COLLISION_SPATIAL_GRID_SIZE;
        i64 max_y = (i64)(cur_transform->pos.y + size.y) / MINT_COLLISION_SPATIAL_GRID_SIZE;
        for (i64 x = min_x; x <= max_x; x++)
        {
            for (i64 y = min_y; y <= max_y; y++)
            {
                Collision_Cell cell = (Collision_Cell){ .x = x, .y = y };
                Array* indices = hashmap_get(cells, &cell);
                if (indices == NULL)
                {
                    continue;
                }
                for (u64 i = 0; i < indices->length; i++)
                {
                    if (others_count >= others_capacity)
                    {
                        u64 new_capacity = others_capacity * 2;
                        arena_alloc(memory_context.scratch_arena, sizeof(u64) * (new_capacity - others_capacity), alignof(u64), MINT_ALLOCATION_ZERO);
                        others_capacity = new_capacity;
                    }
                
                    others[others_count++] = *(u64*)(array_get(indices, i));
                }
            }
        }


        // just assume that it collides, if it doesnt its literally like... 8 bytes wasted... its really whatever man.
        if (system->sparse->capacity <= cur_body->entity)
        {
            u64 capacity = (u64)(cur_body->entity * 1.5) + 1;
            array_reserve(system->sparse, capacity);
            system->sparse->length = cur_body->entity + 1;
        }
        E_ARR(system->sparse)[cur_body->entity] = system->dense->length;

        Collision_Component* cur_collision = cur_body->collision;
        for (u64 i = 0; i < others_count; i++)
        {
            Component_Body* other_body = &bodies[others[i]];
            Collision_Component* other_collision = other_body->collision;
            Transform_Component* other_transform = other_body->transform;

            // grab each index... and run a collision test.
            if (others[i] == cur) { continue; }
            if (!(other_collision->source & cur_collision->filter)) { continue; }

            Mint_Collision_Geometry other_shape = determine_geometry(other_body->entity);
            void* other_shape_primitive;
            switch (other_shape)
            {
                case MINT_RECTANGLE:
                    Rectangle_Geometry* r = arallocate(memory_context.scratch_arena, Rectangle_Geometry, MINT_ALLOCATION_NONE);
                    *r = RECT(other_transform->pos, MINT_COMPONENT(other_body->entity, Rectangle)->size);
                    other_shape_primitive = r;
                    break;
            }
            
            Collision_Result_Queryable queryable = (Collision_Result_Queryable){.result = (collision_queries[cur_shape][other_shape](cur_shape_primitive, other_shape_primitive)), .a = cur_body->entity, .b = other_body->entity};
            if (!queryable.result.hit) { continue; }


            Collision_Result_Queryable_Array* collisions = array_get(system->dense, E_ARR(system->sparse)[cur_body->entity]);
            if (collisions == NULL)
            {
                Collision_Result_Queryable_Array* new = (Collision_Result_Queryable_Array*)arena_alloc(memory_context.frame_arena, sizeof(Collision_Result_Queryable_Array), alignof(Collision_Result_Queryable_Array), MINT_ALLOCATION_ZERO);
                new->array = (Collision_Result_Queryable*)arallocate_n(memory_context.frame_arena, Collision_Result_Queryable, 4, MINT_ALLOCATION_ZERO);
                new->current = 0;
                new->count = 4;
                array_push(system->dense, new);
                collisions = array_get(system->dense, E_ARR(system->sparse)[cur_body->entity]);
            }

            // now we gotta actually handle the collisions array push...
            if (collisions->count <= collisions->current)
            {
                u64 new_count = collisions->count * 2;
                arallocate_n(memory_context.frame_arena, Collision_Result_Queryable, (new_count - collisions->count), MINT_ALLOCATION_ZERO);
                collisions->count = new_count;
            }
            collisions->array[collisions->current++] = queryable;
            array_push(system->entities, &cur_body->entity);

            E_ARR(system->sparse)[cur_body->entity] = system->dense->length - 1;
        }

        others_count = 0;
    }
        
    arena_popto(memory_context.scratch_arena, mark);
}

Collision_Result_Queryable_Array* mint_collision_system_query(Mint_Collision_System* system, Entity e);

/*
(A) Figure out the geometry of the entity.
(B) Grab all the cells necessary
(C) Flatten entity arrays into 1 contiguous array, then, for each entity
    (A) Figure out if the two entities even need a collision check (filtering),
    (B) Figure out the second entities geometry, 
    (C) Actually query the collision,
    (D) Store the collision data inside of both entities, (and in the future, id have to increment whatever counts i have for the heuristic).
*/
