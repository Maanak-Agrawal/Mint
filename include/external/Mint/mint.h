#include "core/types.h"
#include "window/window.h"

typedef struct
{
    const char* config;
    b8 enabled;
} Mint_Subsystem_Configuration;

typedef struct
{
    // configs/mutable data.
    Mint_Subsystem_Configuration file_center_config;
    Mint_Subsystem_Configuration logger_config;
    Mint_Subsystem_Configuration ecs_config;
    Mint_Subsystem_Configuration window_config;
    Mint_Subsystem_Configuration graphics_config;
    Mint_Subsystem_Configuration input_config;
    Window_Desc window_desc;
    u64 fps;
    b8 physics_on;

    // immutable engine state:
    b8 hotswap_enabled;
} Mint_Desc;

/*
 *  Returns a descriptor that will activate all subsystems using the default configs (held under data/defaults/configs/)
 *      defaults to 60 fps and no hotswap.
 */
Mint_Desc mint_desc_default();
void mint_init(Mint_Desc desc);
void mint_shutdown();
void mint_begin();
void mint_end();
void mint_simulate();
void mint_toggle_hotswap();
b8 mint_should_simulate();
