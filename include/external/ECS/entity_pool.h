#include"ECS/entity.h"
#include"allocators/freelist.h"
#include"data_structures/array.h"

typedef struct
{
    // Essentially just a pool allocator in the context of each pool.
    Freelist* allocator;

    // MAKE THIS A BUFFER
    // entitites[Entity] = Index in Dense for Component location (must be multiplied by component size, since dense is a byte array)
    Array* sparse;

    // MAKE THIS A BUFFER
    // a list of entities that this component pool has components stored for.
    Array* entities;

    // MAKE THIS A BUFFER
    // byte array of components
    Array* components;
} Mint_Component_Pool;

// Here so that views can easily query :)
#define COMP_POOL_ENTITY_ARR_AT(pool, index) (((Entity*)(pool->entities->data))[index])
/*
 *  Creates a component pool that is dedicated to a specific memory layout.
 *  Max Memory consumption will be (component_size + component_alignment) * max_components;
 *      something like a Transform component pool will have a much greater max component when compared to something such as a
 *      Collider component pool.
 */
Mint_Component_Pool mint_component_pool_create(const u64 component_size, const u64 component_alignment, const u64 max_components);

/*
 *  Frees all components and invalidates the pool.
 *  Guards on NULL.
 */
void mint_component_pool_destroy(Mint_Component_Pool* pool);

/*
 *  Adds an entity to the component pool. Copies in the data; must be accessed via 'get' to have persistent pointer.
 *  No NULL pool guards (for speed)
 */
void mint_component_pool_push(Mint_Component_Pool* pool, const Entity entity, const u8* data);

/*
 *  Null if no component exists for given entity; void* to the component if it does exist.
 *  No NULL pool guards (for speed)
 */
void* mint_component_pool_get(const Mint_Component_Pool* pool, const Entity entity);

/*
 *  False if a component pool doesnt contain an entity; true if it does.
 *  No NULL pool guards (for speed)
 */
b8 mint_component_pool_contains(const Mint_Component_Pool* pool, const Entity entity);


/*
 *  O(1) removal of an entity's component (if it exists). Does not preserve order.
 */
void mint_component_pool_remove(Mint_Component_Pool* pool, const Entity entity);
