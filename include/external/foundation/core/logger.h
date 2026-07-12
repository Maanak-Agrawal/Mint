#pragma once
#include "platform/file.h"

#if defined(MEMORY_DEBUG) || defined(DEBUG)
    #define MEMORY_LOG(...) do { mint_log(__VA_ARGS__); } while(0)

#else
    #define MEMORY_LOG(...) do { } while(0)

#endif

#if defined(DATA_STRUCTURE_DEBUG) || defined(DEBUG)
    #define DATA_STRUCTURE_LOG(...) do { mint_log(__VA_ARGS__); } while(0)

#else
    #define DATA_STRUCTURE_LOG(...) do { } while(0)

#endif

#if defined(GRAPHICS_DEBUG) || defined(DEBUG)
    #define GRAPHICS_LOG(...) do { mint_log(__VA_ARGS__); } while(0)

#else
    #define GRAPHICS_LOG(...) do { } while(0)

#endif

typedef enum
{
    MINT_LOG_ENGINE         = 1 << 0,
    MINT_LOG_GRAPHICS       = 1 << 1,
    MINT_LOG_MEMORY         = 1 << 2,
    MINT_LOG_DATASTRUCTURE  = 1 << 3,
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
Mint_Log_Handle mint_find_log(Mint_File_Handle* file);
Mint_Log_Handle mint_log_default();

void mint_log(Mint_Log_Handle log, Mint_Log_Channel channel, Mint_Log_Level level, const char* fmt, ...);

