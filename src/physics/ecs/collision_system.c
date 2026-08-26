#include "ECS/log.h"
#include "physics/ecs/collision_system.h"
#include "ECS/entity_registry.h"
#include "ECS/components/transform.h"
#include "ECS/components/rectangle.h"
#include "data_structures/buffer.h"
#include "physics/components/collision.h"
#include "platform/virtual_memory.h"
#include "math/constants.h"
#include "input/input.h"

typedef enum
{
    MINT_RECTANGLE_COLLISION_GEO,
    MINT_CIRCLE_COLLISION_GEO,
    MINT_COLLISION_GEO_COUNT
} Mint_Collision_Geometry;

static Mint_Components required_components_rect[] = {
    Mint_Transform, Mint_Collision, Mint_Rectangle, Mint_Body_Type
};

// Theoretical circle, whenever i add that in as well.
// static Mint_Components required_components_circle[] = {
    // Mint_Transform, Mint_Collision, Mint_Circle
// };

static Collision_Function collision_query_funcs[MINT_COLLISION_GEO_COUNT][MINT_COLLISION_GEO_COUNT] = {
    { collision_rect_rect_generic, collision_rect_circle_generic },
    { collision_circle_circle_generic, collision_circle_rect_generic }
};

// We can derive the geometry incredibly easily with this information.
typedef struct
{
    Mint_Collision_Geometry geometry_type;
    Vec2 pos;
    Vec2 size;
} Internal_Geometry;

typedef struct
{
    Collision_Component* collision;
    Entity entity;
    Internal_Geometry geometry;
} Component_Set;

struct Mint_Collision_System 
{
    Mint_View rectangle_view;
    // Future circle
    // Mint_View circle_view;

    Freelist* freelist;

    // collision cell -> index into buffer right below
    Hashmap spatial_hash;
    // array of buffers -> array of components
    Component_Set** bodies;

    u64* sparse;
    Collision_Result_Queryable** dense;
    Entity* entities;
};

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

Internal_Geometry get_geometry(Entity e, Transform_Component* transform)
{
    if (MINT_HAS_COMPONENT(e, Rectangle))
    {
        Rectangle_Component* rect = MINT_COMPONENT(e, Rectangle);
        return (Internal_Geometry){ .geometry_type = MINT_RECTANGLE_COLLISION_GEO, .size = rect->size, .pos = transform->pos };
    }

    // Future circle
    // if (MINT_HAS_COMPONENT(e, Circle))
    // {
        // return (Internal_Geometry){ .geometry=MINT_RECTANGLE_COLLISION_GEO, MINT_COMPONENT(e, Circle) };
    // }
}

// Here so we can allocate once and derive into that; as opposed to repeated allocations (per derivation).
u64 get_max_size()
{
    return MINT_MAX(sizeof(Rectangle_Geometry), sizeof(Circle_Geometry));
}

u64 get_max_align()
{
    return MINT_MAX(alignof(Rectangle_Geometry), alignof(Circle_Geometry));
}

void derive_geometry(Internal_Geometry g, void* out)
{
    switch (g.geometry_type)
    {
        case MINT_RECTANGLE_COLLISION_GEO:
            *(Rectangle_Geometry*)out = RECT(g.pos, g.size);
            break;
        default:
            break;
    }
}

Vec2 compress_position(f32 x, f32 y)
{
    return (Vec2){.x = x / MINT_COLLISION_SPATIAL_GRID_SIZE, .y = y / MINT_COLLISION_SPATIAL_GRID_SIZE};
}

Collision_Cell get_cell(Vec2 pos)
{
    Vec2 compressed = compress_position(pos.x, pos.y);
    return (Collision_Cell){ .x = compressed.x, .y = compressed.y };
}

Mint_Collision_System* mint_collision_system_create(void)
{
    Mint_Collision_System* system = arallocate(memory_context.persistent_arena, Mint_Collision_System, MINT_ALLOCATION_NONE);
    *system = (Mint_Collision_System){
        .rectangle_view = mint_ECS_view(required_components_rect, 4),
        .freelist = freelist_create(MB(64), vm_page_size())
    };
    system->spatial_hash = hashmap_create(memory_context.persistent_heap, Hashmap_Owned, sizeof(Collision_Cell), alignof(Collision_Cell), sizeof(u64), alignof(u64), collision_cell_hash, collision_cell_equals);
    buffer_create(system->bodies, memory_context.persistent_heap);
    buffer_create(system->sparse, system->freelist);
    buffer_create(system->dense, system->freelist);
    buffer_create(system->entities, system->freelist);
    return system;
}

void mint_collision_system_destroy(Mint_Collision_System* system)
{
    hashmap_destroy(&system->spatial_hash);
    buffer2d_destroy(system->bodies);
    buffer2d_destroy(system->dense);
    buffer_destroy(system->sparse);
    buffer_destroy(system->entities);
    freelist_destroy(system->freelist);
}

void mint_collision_system_process(Mint_Collision_System* system)
{
    u64 mark = memory_context.scratch_arena->pos;

    for (u64 i = 0; i < buffer_length(system->dense); i++)
    {
        buffer_clear(system->dense[i]);
    }
    for (u64 i = 0; i < buffer_length(system->bodies); i++)
    {
        buffer_clear(system->bodies[i]);
    }
    // buffer_clear(system->sparse);
    // buffer_clear(system->entities);

    // work through the rectangle queries, put into generics:
    Mint_View* cur_view = &system->rectangle_view;
    mint_view_index(cur_view);
    Entity e = mint_view_next(cur_view);
    while (e != (u64)(-1))
    {
        // pull in components:
        Transform_Component* transform = MINT_COMPONENT(e, Transform);
        Collision_Component* collision = MINT_COMPONENT(e, Collision);
        Rectangle_Component* rectangle = MINT_COMPONENT(e, Rectangle);
        Collision_Cell cell = get_cell(transform->pos);
        u64* p_body_index = hashmap_get(&system->spatial_hash, &cell);
        u64 body_index;
        Component_Set* components;
        if (p_body_index == NULL)
        {
            buffer_create(components, memory_context.persistent_heap);
            buffer_push(system->bodies, components);
            u64 new_index = buffer_length(system->bodies) - 1;
            p_body_index = &new_index;
            body_index = new_index;
            hashmap_put(&system->spatial_hash, &cell, p_body_index, NULL);
        }
        else
        {
            body_index = *p_body_index;
        }
        components = system->bodies[body_index];
        Component_Set entity_set = (Component_Set){
            .collision = collision,
            .entity = e,
            .geometry = (Internal_Geometry){ .geometry_type = MINT_RECTANGLE_COLLISION_GEO, .pos = transform->pos, .size = rectangle->size }
        };
        buffer_push(components, entity_set);
        system->bodies[body_index] = components;

        e = mint_view_next(cur_view);
    }

    // query collisions:
    // collect the rest of the collisions into the spatial hash + bodies buffer.
    Hashmap_Iterator iterator = hashmap_iterator(&system->spatial_hash);
    u64* index = hashmap_next(&iterator);
    void* cur_geo = arena_alloc(memory_context.scratch_arena, get_max_size(), get_max_align(), MINT_ALLOCATION_NONE);
    void* other_geo = arena_alloc(memory_context.scratch_arena, get_max_size(), get_max_align(), MINT_ALLOCATION_NONE);
    while (index != NULL)
    {
        // grab the component array:
        Component_Set* component_array = system->bodies[*index];
        for (u64 i = 0; i < buffer_length(component_array); i++)
        {
            Component_Set cur = component_array[i];
            derive_geometry(cur.geometry, cur_geo);

            Internal_Geometry cur_geometry = cur.geometry;
            i64 min_x = compress_position(cur_geometry.pos.x, cur_geometry.pos.y).x;
            i64 max_x = compress_position(cur_geometry.pos.x + cur_geometry.size.x, cur_geometry.pos.y).x;
            i64 min_y = compress_position(cur_geometry.pos.x, cur_geometry.pos.y).y;
            i64 max_y = compress_position(cur_geometry.pos.x, cur_geometry.pos.y + cur_geometry.size.y).y;

            if (input_key_pressed(MK_Z))
            {
                ENGINE_DEBUG("Cur=%u pos=%v2 size=%v2 minx=%i maxx=%i miny=%i maxy=%i", cur.entity, cur_geometry.pos, cur_geometry.size, min_x, max_x, min_y, max_y);
            }

            u64 dense_index;
            Collision_Result_Queryable* cur_query;
            if (! (cur.entity < buffer_capacity(system->sparse) &&
                    system->sparse[cur.entity] < buffer_length(system->dense) &&
                    system->entities[system->sparse[cur.entity]] == cur.entity))
            {
                dense_index = buffer_length(system->dense);
                buffer_create(cur_query, memory_context.persistent_heap);
                buffer_push(system->dense, cur_query);
                buffer_push(system->entities, cur.entity);
                buffer_reserve(system->sparse, cur.entity + 1);
                system->sparse[cur.entity] = dense_index;
            }
            else
            {
                dense_index = system->sparse[cur.entity];
            }
            cur_query = system->dense[dense_index];
            for (i64 x = min_x; x <= max_x; x++)
            {
                for (i64 y = min_y; y <= max_y; y++)
                {
                    Collision_Cell other_cell = (Collision_Cell){.x = x, .y = y};
                    u64* other_index = hashmap_get(&system->spatial_hash, &other_cell);
                    if (other_index == NULL) { continue; }
                    Component_Set* other_array = system->bodies[*other_index];
                    for (u64 v = 0; v < buffer_length(other_array); v++)
                    {
                        // now actually query collisions between the two components:
                        Component_Set other = other_array[v];
                        if (input_key_pressed(MK_Z))
                        {
                            ENGINE_DEBUG("    other=%u pos=%v2 cell=(%i, %i) size=%v2", other.entity, other.geometry.pos, other_cell.x, other_cell.y, other.geometry.size);
                        }
                        if (other.entity == cur.entity) { continue; }
                        if (!((other.collision->source & cur.collision->filter) || (cur.collision->source & other.collision->filter))) { if (input_key_pressed(MK_Z)) { ENGINE_DEBUG("        filter denied"); } continue; }
                        derive_geometry(other.geometry, other_geo);
                        Collision_Result result = collision_query_funcs[cur.geometry.geometry_type][other.geometry.geometry_type](cur_geo, other_geo);
                        if (result.hit)
                        {
                            if (input_key_pressed(MK_Z))
                            {
                                ENGINE_DEBUG("        detected collision!");
                            }
                            Collision_Result_Queryable queryable = (Collision_Result_Queryable){ .a = cur.entity, .b = other.entity, .result = result };
                            buffer_push(cur_query, queryable);
                            system->dense[dense_index] = cur_query;
                        }
                    }
                }
            }
        }
    
        index = hashmap_next(&iterator);
    }

    
    arena_popto(memory_context.scratch_arena, mark);
}

Collision_Result_Queryable* mint_collision_system_query(Mint_Collision_System* system, Entity e)
{
    if (e < buffer_capacity(system->sparse) &&
            system->sparse[e] < buffer_length(system->dense) &&
            system->entities[system->sparse[e]] == e)
    {
        return system->dense[system->sparse[e]];
    }
    return NULL;
}
