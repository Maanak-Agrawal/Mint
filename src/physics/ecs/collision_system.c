#include "physics/ecs/collision_system.h"
#include "ECS/entity_registry.h"
#include "ECS/components/transform.h"
#include "ECS/components/rectangle.h"
#include "ECS/components/circle.h"
#include "physics/components/collision.h"
#include <string.h>
#include "data_structures/buffer.h"
#include "platform/virtual_memory.h"
#include "math/constants.h"
#include "core/logger.h"

#define MINT_COLLISION_HASH_TABLE_SIZE (1u << 19) // 524288 slots, power of two, never resized
#define MINT_MAX_ENTITIES 350000 // sized to your target concurrent entity count

typedef struct
{
    i64 x;
    i64 y;
} Collision_Cell;

typedef enum { SHAPE_RECT, SHAPE_CIRCLE } Shape_Type;
typedef union
{
    Rectangle_Geometry rect;
    Circle_Geometry circle;
} Raw_Geometry;

typedef struct
{
    Entity id;
    Shape_Type shape;
    Raw_Geometry geometry;
    u16 reach;
} Spatial_Entry;

typedef struct
{
    Entity eid;
    u64 cell_index;
    Shape_Type shape;
    Raw_Geometry geometry;
    u16 reach;
} Pending_Entry;

typedef struct
{
    Collision_Cell coord;
    u64 start;
    u64 count;
    u16 max_reach;
} Cell_Slot;

typedef struct
{
    Spatial_Entry* entries;
    Cell_Slot* cells;
    u64* cursor;
} Spatial_Hash;

// Per-entity range into `results`, keyed directly by entity index (no hashing -
// this is a direct-mapped table, unlike the cell hash, since entity indices are
// already dense/bounded by MINT_MAX_ENTITIES).
typedef struct
{
    u64 start;
    u64 count;
} Entity_Collision_Range;

struct Mint_Collision_System
{
    Mint_View rectangle_view;
    Mint_View circle_view;
    Spatial_Hash spatial_hash;
    Pending_Entry* pending_entries;      // reused every frame, cleared not freed

    Collision_Result_Queryable* results;           // reused every frame, cleared not freed - the "dense data"
    Entity_Collision_Range* sparse;      // fixed size MINT_MAX_ENTITIES, entity index -> range in `refs`
    u64* sparse_cursor;                  // fixed size MINT_MAX_ENTITIES, per-frame scratch write-head
    u64* refs;                           // reused every frame - indices into `results`, 2 per result
};

static Mint_Components required_components_rect[] = { Mint_Transform, Mint_Collision, Mint_Rectangle };
static Mint_Components required_components_circle[] = { Mint_Transform, Mint_Collision, Mint_Circle };

typedef Collision_Result (*Narrow_Phase_Fn)(Raw_Geometry a, Raw_Geometry b);
static Collision_Result nf_rect_rect(Raw_Geometry a, Raw_Geometry b) { return col_rr(a.rect, b.rect); }
static Collision_Result nf_circle_circle(Raw_Geometry a, Raw_Geometry b) { return col_cc(a.circle, b.circle); }
static Collision_Result nf_rect_circle(Raw_Geometry a, Raw_Geometry b) {
//        ENGINE_INFO("using rc");
     return col_rc(a.rect, b.circle); }
static Collision_Result nf_circle_rect(Raw_Geometry a, Raw_Geometry b)
{
 //   ENGINE_INFO("using cr");
    Collision_Result result = col_rc(b.rect, a.circle);
    result.normal = vec2_scale(result.normal, 1.0f); // keep "a -> b" convention
    return result;
}
static Narrow_Phase_Fn narrow_phase_table[2][2] = {
    [SHAPE_RECT][SHAPE_RECT]     = nf_rect_rect,
    [SHAPE_RECT][SHAPE_CIRCLE]   = nf_rect_circle,
    [SHAPE_CIRCLE][SHAPE_RECT]   = nf_circle_rect,
    [SHAPE_CIRCLE][SHAPE_CIRCLE] = nf_circle_circle,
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

Vec2 compress_position(f32 x, f32 y)
{
    return (Vec2){ .x = floorf(x / MINT_COLLISION_SPATIAL_GRID_SIZE), .y = floorf(y / MINT_COLLISION_SPATIAL_GRID_SIZE) };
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
        .rectangle_view = mint_ECS_view(required_components_rect, 3),
        .circle_view = mint_ECS_view(required_components_circle, 3),
        .spatial_hash = (Spatial_Hash){ .entries = NULL, .cells = NULL, .cursor = NULL },
        .pending_entries = NULL,
        .results = NULL,
        .refs = NULL,
    };

    buffer_create(system->spatial_hash.entries, memory_context.persistent_heap);
    buffer_create(system->pending_entries, memory_context.persistent_heap);
    buffer_reserve(system->pending_entries, 4096);

    buffer_create(system->results, memory_context.persistent_heap);
    buffer_reserve(system->results, 4096);

    buffer_create(system->refs, memory_context.persistent_heap);
    buffer_reserve(system->refs, 8192);

    system->spatial_hash.cells = arallocate_n(memory_context.persistent_arena, Cell_Slot, MINT_COLLISION_HASH_TABLE_SIZE, MINT_ALLOCATION_ZERO);
    system->spatial_hash.cursor = arallocate_n(memory_context.persistent_arena, u64, MINT_COLLISION_HASH_TABLE_SIZE, MINT_ALLOCATION_ZERO);

    system->sparse = arallocate_n(memory_context.persistent_arena, Entity_Collision_Range, MINT_MAX_ENTITIES, MINT_ALLOCATION_ZERO);
    system->sparse_cursor = arallocate_n(memory_context.persistent_arena, u64, MINT_MAX_ENTITIES, MINT_ALLOCATION_ZERO);

    return system;
}

void mint_collision_system_destroy(Mint_Collision_System* system)
{
    buffer_destroy(system->spatial_hash.entries);
    buffer_destroy(system->pending_entries);
    buffer_destroy(system->results);
    buffer_destroy(system->refs);
    // cells/cursor/sparse/sparse_cursor live in the persistent arena - no separate free
}

void process_rectangles(Mint_Collision_System* system)
{
    u64 mark = memory_context.scratch_arena->pos;
    mint_view_index(&system->rectangle_view);

    Entity e = mint_view_next(&system->rectangle_view);
    while (e != (u64)(-1))
    {
        Transform_Component* transform = MINT_COMPONENT(e, Transform);
        Rectangle_Component* rectangle = MINT_COMPONENT(e, Rectangle);
        Vec2 pos = vec2_add(transform->pos, rectangle->offset);

        Vec2 half_reach = vec2_scale(rectangle->size, 0.5f);
        Vec2 center = vec2_add(pos, half_reach);
        Collision_Cell cell = get_cell(center);
        u64 index = collision_cell_hash(&cell) & (MINT_COLLISION_HASH_TABLE_SIZE - 1);

        system->spatial_hash.cells[index].count += 1;
        system->spatial_hash.cells[index].coord = cell;
        f32 reach = vec2_len(half_reach);
        u32 cell_reach = (u32)(ceilf(reach / MINT_COLLISION_SPATIAL_GRID_SIZE));
        if (cell_reach > system->spatial_hash.cells[index].max_reach)
        {
            system->spatial_hash.cells[index].max_reach = cell_reach;
        }

        buffer_push(system->pending_entries, ((Pending_Entry){
            .eid = e,
            .cell_index = index,
            .shape = SHAPE_RECT,
            .reach = (u16)(cell_reach),
            .geometry = { .rect = (Rectangle_Geometry){ .pos = pos, .size = rectangle->size } }
        }));

        e = mint_view_next(&system->rectangle_view);
    }
    arena_popto(memory_context.scratch_arena, mark);
}

void process_circles(Mint_Collision_System* system)
{
    u64 mark = memory_context.scratch_arena->pos;
    mint_view_index(&system->circle_view);

    Entity e = mint_view_next(&system->circle_view);
    while (e != (u64)(-1))
    {
        Transform_Component* transform = MINT_COMPONENT(e, Transform);
        Circle_Component* circle = MINT_COMPONENT(e, Circle);
        Vec2 pos = vec2_add(transform->pos, circle->offset);
        Collision_Cell cell = get_cell(pos);
        u64 index = collision_cell_hash(&cell) & (MINT_COLLISION_HASH_TABLE_SIZE - 1);

        system->spatial_hash.cells[index].count += 1;
        system->spatial_hash.cells[index].coord = cell;
        u32 cell_reach = (u32)(ceilf(circle->radius / MINT_COLLISION_SPATIAL_GRID_SIZE));
        if (cell_reach > system->spatial_hash.cells[index].max_reach)
        {
            system->spatial_hash.cells[index].max_reach = cell_reach;
        }

        buffer_push(system->pending_entries, ((Pending_Entry){
            .eid = e,
            .cell_index = index,
            .shape = SHAPE_CIRCLE,
            .reach = (u16)(cell_reach),
            .geometry = { .circle = (Circle_Geometry){ .center=pos, .radius=circle->radius } }
        }));

        e = mint_view_next(&system->circle_view);
    }
    arena_popto(memory_context.scratch_arena, mark);

}

// Pushes into system->results only - the entity-indexed sparse/refs structure
// is built afterward, in one pass over the completed results buffer, since we
// don't know each entity's final count until every pair this frame has run.
static void mint_collision_try_pair(Mint_Collision_System* system, Spatial_Entry a, Spatial_Entry b)
{
    Collision_Component* ca = MINT_COMPONENT(a.id, Collision);
    Collision_Component* cb = MINT_COMPONENT(b.id, Collision);
    if (!((ca->filter & cb->source) || (cb->filter & ca->source)))
    {
        return;
    }

    Collision_Result result = narrow_phase_table[a.shape][b.shape](a.geometry, b.geometry);
    if (!result.hit)
    {
        return;
    }

    Collision_Result_Queryable queryable = (Collision_Result_Queryable){ .a = a.id, .b = b.id, .result = result };
    buffer_push(system->results, queryable);
}

// Builds the sparse (entity -> range) + refs (dense indices into results) structure.
// Must run AFTER the full broad-phase sweep, since it needs the complete results
// buffer to know each entity's final count before it can compute start offsets.
static void mint_collision_build_entity_index(Mint_Collision_System* system)
{
    memset(system->sparse, 0, MINT_MAX_ENTITIES * sizeof(Entity_Collision_Range));

    for (u64 i = 0; i < buffer_length(system->results); i++)
    {
        Collision_Result_Queryable* r = &system->results[i];
        system->sparse[r->a].count += 1;
        system->sparse[r->b].count += 1;
    }

    u64 running = 0;
    for (u64 i = 0; i < MINT_MAX_ENTITIES; i++)
    {
        system->sparse[i].start = running;
        system->sparse_cursor[i] = running;
        running += system->sparse[i].count;
    }

    buffer_reserve(system->refs, running);
    for (u64 i = 0; i < buffer_length(system->results); i++)
    {
        Collision_Result_Queryable* r = &system->results[i];

        system->refs[system->sparse_cursor[r->a]++] = i;
        system->refs[system->sparse_cursor[r->b]++] = i;
    }
}

void mint_collision_system_process(Mint_Collision_System* system)
{
    Spatial_Hash* spatial_hash = &system->spatial_hash;

    memset(spatial_hash->cells, 0, MINT_COLLISION_HASH_TABLE_SIZE * sizeof(Cell_Slot));
    buffer_clear(system->pending_entries);
    buffer_clear(system->results);

    process_rectangles(system);
    process_circles(system);

    u64 running = 0;
    for (u64 i = 0; i < MINT_COLLISION_HASH_TABLE_SIZE; i++)
    {
        spatial_hash->cells[i].start = running;
        spatial_hash->cursor[i] = running;
        running += spatial_hash->cells[i].count;
    }

    buffer_reserve(spatial_hash->entries, buffer_length(system->pending_entries));
    for (u64 i = 0; i < buffer_length(system->pending_entries); i++)
    {
        Pending_Entry entry = system->pending_entries[i];
        u64 slot = spatial_hash->cursor[entry.cell_index]++;
        Spatial_Entry new = (Spatial_Entry){
            .id = entry.eid,
            .shape = entry.shape,
            .geometry = entry.geometry,
            .reach = entry.reach,
        };
        spatial_hash->entries[slot] = new;
    }

    static const i8 forward_neighbor_offsets[4][2] = {
        { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 }
    };

    for (u64 i = 0; i < MINT_COLLISION_HASH_TABLE_SIZE; i++)
    {
        Cell_Slot* slot = &spatial_hash->cells[i];
        if (slot->count == 0)
            continue;

        for (u64 a = slot->start; a < slot->start + slot->count; a++)
            for (u64 b = a + 1; b < slot->start + slot->count; b++)
                mint_collision_try_pair(system, spatial_hash->entries[a], spatial_hash->entries[b]);

        // for (u64 n = 0; n < 4; n++)
        // {
            // Collision_Cell neighbor_coord = {
                // .x = slot->coord.x + forward_neighbor_offsets[n][0],
                // .y = slot->coord.y + forward_neighbor_offsets[n][1],
            // };
            // u64 neighbor_index = collision_cell_hash(&neighbor_coord) & (MINT_COLLISION_HASH_TABLE_SIZE - 1);
            // Cell_Slot* neighbor = &spatial_hash->cells[neighbor_index];
            // if (neighbor->count == 0)
                // continue;

            // for (u64 a = slot->start; a < slot->start + slot->count; a++)
                // for (u64 b = neighbor->start; b < neighbor->start + neighbor->count; b++)
                    // mint_collision_try_pair(system, spatial_hash->entries[a], spatial_hash->entries[b]);
        // }

        // cross-cell: full ring sized by this cell's max_reach - the forward-4 template
        // is gone, since it silently misses pairs once reach varies across entities
        i64 r = (i64)slot->max_reach;
        for (i64 dy = -r; dy <= r; dy++)
        {
            for (i64 dx = -r; dx <= r; dx++)
            {
                if (dx == 0 && dy == 0)
                {
                    continue;
                }

                Collision_Cell neighbor_coord = { .x = slot->coord.x + dx, .y = slot->coord.y + dy };
                u64 neighbor_index = collision_cell_hash(&neighbor_coord) & (MINT_COLLISION_HASH_TABLE_SIZE - 1);
                Cell_Slot* neighbor = &spatial_hash->cells[neighbor_index];
                if (neighbor->count == 0)
                {
                    continue;
                }

                i64 offset_dist = MINT_ABS(dx) > MINT_ABS(dy) ? MINT_ABS(dx) : MINT_ABS(dy); // chebyshev distance to this neighbor
                for (u64 a = slot->start; a < slot->start + slot->count; a++)
                {
                    // cheap per-entity skip: this specific entity doesn't reach this specific
                    // neighbor cell, so don't pay for the nested loop against it at all
                    if (spatial_hash->entries[a].reach < offset_dist)
                    {
                        continue;
                    }

                    for (u64 b = neighbor->start; b < neighbor->start + neighbor->count; b++)
                    {
                        if (a >= b && spatial_hash->entries[b].reach >= offset_dist)
                        {
                            continue;
                        }
                        mint_collision_try_pair(system, spatial_hash->entries[a], spatial_hash->entries[b]);
                    }
                }
            }
        }
    }

    mint_collision_build_entity_index(system);
}

Collision_Result_Queryable* mint_collision_query(Mint_Collision_System* system, Entity e)
{
    Entity_Collision_Range* range = &system->sparse[e];
    Collision_Result_Queryable* out_results = NULL;
    buffer_create(out_results, memory_context.persistent_heap);
    buffer_reserve(out_results, range->count);
    for (u64 i = 0; i < range->count; i++)
    {
        Collision_Result_Queryable* result = &system->results[system->refs[range->start + i]];
        buffer_push(out_results, *result);
    }
    return out_results;
}
