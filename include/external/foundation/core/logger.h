#pragma once
#include "platform/file.h"
#include <stdlib.h>

// None of these are tied to a subsystem.

#define ENGINE_TRACE(...) (mint_log(mint_log_default(), MINT_LOG_ENGINE, MINT_LOG_TRACE, __VA_ARGS__))
#define ENGINE_DEBUG(...) (mint_log(mint_log_default(), MINT_LOG_ENGINE, MINT_LOG_DEBUG, __VA_ARGS__))
#define ENGINE_INFO(...) (mint_log(mint_log_default(), MINT_LOG_ENGINE, MINT_LOG_INFO, __VA_ARGS__))
#define ENGINE_WARNING(...) (mint_log(mint_log_default(), MINT_LOG_ENGINE, MINT_LOG_WARN, __VA_ARGS__))
#define ENGINE_ERROR(...) (mint_log(mint_log_default(), MINT_LOG_ENGINE, MINT_LOG_ERROR, __VA_ARGS__))
#define ENGINE_ASSERT(expression, ...) do { if (!(expression)) { ENGINE_ERROR(__VA_ARGS__); abort(); } } while(0)

#define MEMORY_TRACE(...) (mint_log(mint_log_default(), MINT_LOG_MEMORY, MINT_LOG_TRACE, __VA_ARGS__))
#define MEMORY_DEBUG(...) (mint_log(mint_log_default(), MINT_LOG_MEMORY, MINT_LOG_DEBUG, __VA_ARGS__))
#define MEMORY_INFO(...) (mint_log(mint_log_default(), MINT_LOG_MEMORY, MINT_LOG_INFO, __VA_ARGS__))
#define MEMORY_WARNING(...) (mint_log(mint_log_default(), MINT_LOG_MEMORY, MINT_LOG_WARN, __VA_ARGS__))
#define MEMORY_ERROR(...) (mint_log(mint_log_default(), MINT_LOG_MEMORY, MINT_LOG_ERROR, __VA_ARGS__))
#define MEMORY_ASSERT(expression, ...) do { if (!(expression)) { MEMORY_ERROR(__VA_ARGS__); abort(); } } while(0)

#define DATASTRUCTURE_TRACE(...) (mint_log(mint_log_default(), MINT_LOG_DATASTRUCTURE, MINT_LOG_TRACE, __VA_ARGS__))
#define DATASTRUCTURE_DEBUG(...) (mint_log(mint_log_default(), MINT_LOG_DATASTRUCTURE, MINT_LOG_DEBUG, __VA_ARGS__))
#define DATASTRUCTURE_INFO(...) (mint_log(mint_log_default(), MINT_LOG_DATASTRUCTURE, MINT_LOG_INFO, __VA_ARGS__))
#define DATASTRUCTURE_WARNING(...) (mint_log(mint_log_default(), MINT_LOG_DATASTRUCTURE, MINT_LOG_WARN, __VA_ARGS__))
#define DATASTRUCTURE_ERROR(...) (mint_log(mint_log_default(), MINT_LOG_DATASTRUCTURE, MINT_LOG_ERROR, __VA_ARGS__))
#define DATASTRUCTURE_ASSERT(expression, ...) do { if (!(expression)) { DATASTRUCTURE_ERROR(__VA_ARGS__); abort(); } } while(0)

typedef enum
{
    MINT_LOG_ENGINE         = 0,
    MINT_LOG_GRAPHICS       = 1,
    MINT_LOG_MEMORY         = 2,
    MINT_LOG_DATASTRUCTURE  = 3,
    MINT_LOG_FILE_CENTER    = 4,
} Mint_Log_Channel;

// All levels below the current one is active.
typedef enum
{
    MINT_LOG_TRACE  = 0,
    MINT_LOG_DEBUG  = 1,
    MINT_LOG_INFO   = 2,
    MINT_LOG_WARN   = 3,
    MINT_LOG_ERROR  = 4,
} Mint_Log_Level;
typedef i64 Mint_Log_Handle;

void mint_logger_bootload();
void mint_logger_init();
void mint_logger_shutdown();

Mint_Log_Handle mint_logger_register_file(Mint_File_Handle* file);
void mint_logger_register_channel(Mint_Log_Handle logger, Mint_Log_Channel channel, Mint_Log_Level level);
void mint_logger_set_level(Mint_Log_Channel channel, Mint_Log_Level level);
void mint_logger_disable_channel(Mint_Log_Channel channel);
void mint_logger_enable_channel(Mint_Log_Channel channel);
void mint_log_set_limit(Mint_Log_Handle log, u64 log_limit);
Mint_Log_Handle mint_find_log(Mint_File_Handle* file);
Mint_Log_Handle mint_log_default();

void mint_log(Mint_Log_Handle log, Mint_Log_Channel channel, Mint_Log_Level level, const char* fmt, ...);

