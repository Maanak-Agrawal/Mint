#include "Mint/mint.h"
#include "core/logger.h"
#include "file_center/file_center.h"
#include "file_center/hotswap/hotswap.h"
#include "ECS/entity_registry.h"
#include "graphics/graphics.h"
#include "physics/ecs/physics.h"
#include "window/window.h"
#include "input/input.h"
#include "core/frame.h"
#include "job/worker_pool.h"

static b8 mint_initialized = false;
static Mint_Desc mint_desc;

Mint_Desc mint_desc_default()
{
    Mint_Desc desc = (Mint_Desc){0};

    desc.file_center_config = (Mint_Subsystem_Configuration){
        .config = "data/defaults/configs/file_center.json",
        .enabled = true
    };
    desc.logger_config = (Mint_Subsystem_Configuration){
        .config = "data/defaults/configs/log.json",
        .enabled = true
    };
    desc.ecs_config = (Mint_Subsystem_Configuration){
        .config = "data/defaults/configs/ecs.json",
        .enabled = true
    };
    desc.graphics_config = (Mint_Subsystem_Configuration){
        .config = "data/defaults/configs/graphics.json",
        .enabled = true
    };
    desc.input_config = (Mint_Subsystem_Configuration){
        .config = "data/defaults/configs/input.json",
        .enabled = true
    };
    desc.window_config = (Mint_Subsystem_Configuration){
        .config = "data/defaults/configs/window.json",
        .enabled = true
    };

    desc.window_desc = (Window_Desc){
        .width = 800,
        .height = 800,
        .title = "Window made using default mint descriptor",
        .major = 4,
        .minor = 4,
        .profile = MINT_GRAPHICS_PROFILE_CORE 
    };

    desc.fps = 60;
    desc.physics_on = true;
    desc.hotswap_enabled = false;
    return desc;
}

void mint_init(Mint_Desc desc)
{
    if (mint_initialized)
    {
        ENGINE_WARNING("Mint has already been initialized. Ignoring call to mint_init.");
        return;
    }
    mint_initialized = true;
    mint_desc = desc;
    mint_logger_bootload();
    mint_time_init();
    mint_memory_context_init();
    mint_worker_pool_init();
    file_center_init(desc.file_center_config.config);
    if (desc.logger_config.enabled)
    {
        mint_logger_init(desc.logger_config.config);
    }
    if (desc.ecs_config.enabled)
    {
        mint_ECS_init(desc.ecs_config.config);
    }
    if (desc.window_config.enabled)
    {
        mint_window_init(desc.window_config.config);
    }
    if (desc.graphics_config.enabled)
    {
        ENGINE_ASSERT(desc.window_config.enabled, "Cannot enable graphics without window API.");

        // required because graphics needs to know about screen.
        Mint_Window win = mint_window_create(desc.window_desc);
        ENGINE_ASSERT(win != -1, "Cannot create window due to invalid window description. Window_Desc must be valid when a graphics_config is present.");

        mint_graphics_init(desc.graphics_config.config);
    }
    if (desc.input_config.enabled)
    {
        ENGINE_ASSERT(desc.window_config.enabled, "Cannot enable input without window API.");
        input_init(desc.input_config.config);
    }
    if (desc.physics_on)
    {
        mint_physics_init();
    }
    mint_set_fps(desc.fps);
}

void mint_shutdown()
{
    if (!mint_initialized)
    {
        ENGINE_WARNING("Mint has not been initialized. Ignoring call to mint_shutdown.");
        return;
    }
    mint_initialized = false;
    mint_desc = (Mint_Desc){0};
    mint_physics_shutdown();
    mint_graphics_shutdown();
    input_shutdown();
    mint_window_shutdown();
    mint_ECS_shutdown();
    file_center_shutdown();
    mint_worker_pool_shutdown();
    mint_logger_shutdown();
}

void mint_begin()
{
    if (!mint_initialized)
    {
        ENGINE_WARNING("Mint has not been initialized. Ignoring call to mint_begin");
        return;
    }
    mint_frame_start();
    if (mint_desc.hotswap_enabled)
    {
        hotswap_check();
        if (mint_desc.logger_config.enabled)
        {
            mint_logger_hotswap();
        }
        if (mint_desc.window_config.enabled)
        {
            mint_window_hotswap();
        }
        if (mint_desc.logger_config.enabled)
        {
            input_hotswap();
        }
        if (mint_desc.graphics_config.enabled)
        {
            mint_graphics_hotswap();
        }
        if (mint_desc.ecs_config.enabled)
        {
            mint_ECS_hotswap();
        }
    }
    if (mint_desc.input_config.enabled)
    {
        input_update();
    }
}

void mint_end()
{
    if (!mint_initialized)
    {
        ENGINE_WARNING("Mint has not been initialized. Ignoring call to mint_end");
        return;
    }
    if (mint_desc.graphics_config.enabled)
    {
        mint_render();
    }
    arena_clear(memory_context.frame_arena);
    #ifdef MINT_ENABLE_LOG_ALWAYS_FLUSH
        mint_log_flush();
    #endif
    mint_frame_end();
}

void mint_simulate()
{
    if (!mint_should_simulate())
    {
        return;
    }

    if (mint_desc.physics_on)
    {
        mint_physics_simulate();
    }
}

b8 mint_should_simulate()
{
    return (!mint_paused() || mint_in_step());
}

void mint_toggle_hotswap()
{
    if (!mint_initialized)
    {
        ENGINE_WARNING("Mint not initialized; ignoring call to 'mint_toggle_hotswap'");
        return;
    }
    mint_desc.hotswap_enabled = !mint_desc.hotswap_enabled;
    ENGINE_INFO("Toggled hotswap %c.", mint_desc.hotswap_enabled ? "on" : "off");
}
