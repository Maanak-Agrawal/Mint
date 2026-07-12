#pragma once
#include"core/logger.h"

#define GRAPHICS_TRACE(...) (mint_log(mint_log_default(), MINT_LOG_GRAPHICS, MINT_LOG_TRACE, __VA_ARGS__))
#define GRAPHICS_DEBUG(...) (mint_log(mint_log_default(), MINT_LOG_GRAPHICS, MINT_LOG_DEBUG, __VA_ARGS__))
#define GRAPHICS_INFO(...) (mint_log(mint_log_default(), MINT_LOG_GRAPHICS, MINT_LOG_INFO, __VA_ARGS__))
#define GRAPHICS_WARNING(...) (mint_log(mint_log_default(), MINT_LOG_GRAPHICS, MINT_LOG_WARN, __VA_ARGS__))
#define GRAPHICS_ERROR(...) (mint_log(mint_log_default(), MINT_LOG_GRAPHICS, MINT_LOG_ERROR, __VA_ARGS__))
#define GRAPHICS_ASSERT(expression, ...) do { if (!(expression)) { GRAPHICS_ERROR(__VA_ARGS__); abort(); } } while(0)
