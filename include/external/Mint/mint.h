#include "core/types.h"
#include "window/window.h"

typedef struct
{
    const char* file_center_config;
    const char* logger_config;
    const char* ecs_config;
    const char* graphics_config;
    u64 fps;
    Window_Desc window_desc;
    u8 hotswap_enabled;
} Mint_Desc;

void mint_init(Mint_Desc desc);
