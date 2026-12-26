#include "ECS/log.h"
#include "ECS/entity_registry.h"
#include "ECS/components/rectangle.h"
#include "ECS/components/circle.h"
#include "ECS/entity.h"
#include "ECS/view.h"
#include "allocators/arena.h"
#include "core/logger.h"
#include "core/memory.h"
#include "core/memory_context.h"
#include "core/types.h"
#include "data_structures/buffer.h"
#include "ECS/components/transform.h"
#include "file_center/hotswap/hotswap.h"
#include "graphics/components/rectangle_drawable.h"
#include "graphics/components/rectangle_uniform.h"
#include "graphics/components/circle_drawable.h"
#include "graphics/components/circle_uniform.h"
#include "physics/components/body_type.h"
#include "physics/components/acceleration.h"
#include "physics/components/velocity.h"
#include "physics/components/gravity.h"
#include "physics/components/collision.h"
#include "file_center/file_center.h"

static ECS_Registry registry;
static b8 initialized;

void mint_ECS_init(const char* config_path)
{
    initialized = true;
    registry = (ECS_Registry){0};
    registry.config = fc_config_load(config_path);
    if (registry.config != NULL)
    {
        if (config_get_bool(registry.config, "logging"))
        {
            mint_logger_register_channel(mint_default_logger(), MINT_LOG_ECS, config_get_string(registry.config, "log_level").chars);
        }

        #ifdef MINT_ENABLE_HOT_RELOAD
            String_View conf_path_sv = string_view_from_cstr(config_path);
            hotswap_register(&conf_path_sv, ASSET_TYPE_CONFIG);
        #endif
    }
    else
    {
        mint_logger_register_channel(mint_default_logger(), MINT_LOG_ECS, "info");
    }

    buffer_create(registry.entity_freelist, memory_context.persistent_heap);
    buffer_reserve(registry.entity_freelist, 8192);

    MINT_ECS_REGISTER_COMPONENT_POOL(Transform, 10000);
    MINT_ECS_REGISTER_COMPONENT_POOL(Rectangle, 10000);
    MINT_ECS_REGISTER_COMPONENT_POOL(Rectangle_Drawable, 10000);
    // MINT_ECS_REGISTER_COMPONENT_POOL(Rectangle_Uniform, 0);
    MINT_ECS_REGISTER_COMPONENT_POOL(Circle, 10000);
    MINT_ECS_REGISTER_COMPONENT_POOL(Circle_Drawable, 10000);
    // MINT_ECS_REGISTER_COMPONENT_POOL(Circle_Uniform, 0);
    MINT_ECS_REGISTER_COMPONENT_POOL(Velocity, 10000);
    MINT_ECS_REGISTER_COMPONENT_POOL(Acceleration, 10000);
    MINT_ECS_REGISTER_COMPONENT_POOL(Gravity, 10000);
    MINT_ECS_REGISTER_COMPONENT_POOL(Body_Type, 10000);
    MINT_ECS_REGISTER_COMPONENT_POOL(Collision, 10000);
}

void mint_ECS_shutdown()
{
    initialized = false;

    for (u64 i = 0; i < Component_Count; i++)
    {
        Mint_Component_Pool* pool = &registry.component_pool[i]; 
        if (pool->components)
        {
            mint_component_pool_destroy(pool);
        }
    }
    buffer_destroy(registry.entity_freelist);
}

void mint_ECS_hotswap()
{
    if (!initialized)
    {
        ECS_WARNING("mint_ECS_hotswap: ECS not initialized");
        return;
    }
    if (registry.config == NULL || !registry.config->dirty)
    {
        return;
    }

    ECS_INFO("Reloading ECS Config");
    registry.config->dirty = false;
    if (config_get_bool(registry.config, "logging"))
    {
        mint_logger_enable_channel(MINT_LOG_ECS);
        mint_logger_set_level(MINT_LOG_ECS, config_get_string(registry.config, "log_level").chars);
    }
    else
    {
        mint_logger_disable_channel(MINT_LOG_ECS);
    }

}

void mint_ECS_register_component_pool(Mint_Components component, u64 component_size, u64 component_align, u64 max_components)
{
    if (!initialized)
    {
        return;
    }
    ECS_INFO("Registering component pool for component %ec of size %u with aliginment %u with space for %u component : entity pairs", component, component_size, component_align, max_components);
    registry.component_pool[component] = mint_component_pool_create(component_size, component_align, max_components);
}

Entity mint_entity()
{
    Entity e = (u64)(-1);
    if (!initialized)
    {
        return e;
    }
    if (buffer_length(registry.entity_freelist) > 0)
    {
        u64 index = buffer_length(registry.entity_freelist) - 1;
        e = registry.entity_freelist[index];
        buffer_remove(registry.entity_freelist, index);
        return e;
    }

    return registry.cur_entity++;
}

void mint_entity_destroy(Entity entity)
{
    if (!initialized)
    {
        return;
    }

    for (u64 i = 0; i < Component_Count; i++)
    {
        Mint_Component_Pool* pool = &registry.component_pool[i]; 
        if (pool->components)
        {
            mint_component_pool_remove(pool, entity);
        }
    }
    buffer_push(registry.entity_freelist, entity);
}

void mint_entity_add_component(Entity entity, Mint_Components component_type, u8* component)
{
    if (!initialized)
    {
        return;
    }

    Mint_Component_Pool* pool = &registry.component_pool[component_type];
    if (pool->components)
    {
        mint_component_pool_push(pool, entity, component);
    }
}

void mint_entity_destroy_component(Entity entity, Mint_Components component_type)
{
    if (!initialized)
    {
        return;
    }

    Mint_Component_Pool* pool = &registry.component_pool[component_type];
    if (pool->components)
    {
        mint_component_pool_remove(pool, entity);
    }
}

u8* mint_get_component(Entity entity, Mint_Components component)
{
    if (!initialized)
    {
        return NULL;
    }

    Mint_Component_Pool* pool = &registry.component_pool[component];
    if (pool->components)
    {
        return mint_component_pool_get(pool, entity);
    }

    return NULL;
}

Mint_View mint_ECS_view(Mint_Components components[], u64 component_count)
{
    if (!initialized)
    {
        return (Mint_View){0};
    }

    Mint_Component_Pool** pools = arallocate_n(memory_context.persistent_arena, Mint_Component_Pool*, component_count, MINT_ALLOCATION_NONE);
    for (u64 i = 0; i < component_count; i++)
    {
        pools[i] = &registry.component_pool[components[i]];
    }

    return mint_view_create(pools, component_count);
}

