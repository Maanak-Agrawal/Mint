#pragma once
#include"core/logger.h"

/*
 *  File Center logging macros → mint_log on MINT_LOG_FILE_CENTER.
 *  No-op usefully until the logger is bootloaded. file_center_init registers the
 *  channel at TRACE (matches bootload default). ASSERT logs then abort().
 */
#define FILE_CENTER_TRACE(...) (mint_log(mint_default_logger(), MINT_LOG_FILE_CENTER, MINT_LOG_TRACE, __FILE__, __VA_ARGS__))
#define FILE_CENTER_DEBUG(...) (mint_log(mint_default_logger(), MINT_LOG_FILE_CENTER, MINT_LOG_DEBUG, __FILE__, __VA_ARGS__))
#define FILE_CENTER_INFO(...) (mint_log(mint_default_logger(), MINT_LOG_FILE_CENTER, MINT_LOG_INFO, __FILE__, __VA_ARGS__))
#define FILE_CENTER_WARNING(...) (mint_log(mint_default_logger(), MINT_LOG_FILE_CENTER, MINT_LOG_WARN, __FILE__, __VA_ARGS__))
#define FILE_CENTER_ERROR(...) do { mint_log(mint_default_logger(), MINT_LOG_FILE_CENTER, MINT_LOG_ERROR, __FILE__, __VA_ARGS__); mint_log_flush(); } while (false);
#define FILE_CENTER_ASSERT(expression, ...) do { if (!(expression)) { FILE_CENTER_ERROR(__VA_ARGS__); abort(); } } while(0)
