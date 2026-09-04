#include "Mint/mint.h"
#include "ECS/entity_registry.h"
#include "core/logger.h"

static b8 mint_initialized = false;

void mint_init(Mint_Desc desc)
{
    if (mint_initialized)
    {
        ENGINE_WARN("Mint has already been initialized. Ignoring call to mint_init.");
        return;
    }
    mint_initialized = true;
    mint_logger_bootload();
    mint_time_init();
    mint_memory_context_init();
    file_center_init(desc.file_center_config);
    mint_logger_init(desc.logger_config);
}
