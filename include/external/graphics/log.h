#pragma once
#include"core/logger.h"

/*
 *  Graphics-channel log macros (mint.log via mint_default_logger).
 *  Filtered by MINT_LOG_GRAPHICS; bootload default level is INFO.
 *  With MintConfig DEBUG on, TRACE/DEBUG macros are compiled in.
 */
#define GRAPHICS_TRACE(...) (mint_log(mint_default_logger(), MINT_LOG_GRAPHICS, MINT_LOG_TRACE, __FILE__, __VA_ARGS__))
#define GRAPHICS_DEBUG(...) (mint_log(mint_default_logger(), MINT_LOG_GRAPHICS, MINT_LOG_DEBUG, __FILE__, __VA_ARGS__))
#define GRAPHICS_INFO(...) (mint_log(mint_default_logger(), MINT_LOG_GRAPHICS, MINT_LOG_INFO, __FILE__, __VA_ARGS__))
#define GRAPHICS_WARNING(...) (mint_log(mint_default_logger(), MINT_LOG_GRAPHICS, MINT_LOG_WARN, __FILE__, __VA_ARGS__))
#define GRAPHICS_ERROR(...) do { mint_log(mint_default_logger(), MINT_LOG_GRAPHICS, MINT_LOG_ERROR, __FILE__, __VA_ARGS__); mint_log_flush(); } while (false)

/*
 *  Log ERROR and abort() if expression is false.
 */
#define GRAPHICS_ASSERT(expression, ...) do { if (!(expression)) { GRAPHICS_ERROR(__VA_ARGS__); abort(); } } while(0)
