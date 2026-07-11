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
    MINT_LOG_GRAPHICS       = 1 << 0,
    MINT_LOG_MEMORY         = 1 << 1,
    MINT_LOG_DATASTRUCTURE  = 1 << 2,
} Mint_Log_Channel;

typedef enum
{
    MINT_LOG_TRACE,
    MINT_LOG_DEBUG,
    MINT_LOG_INFO,
    MINT_LOG_WARN,
    MINT_LOG_ERROR
} Mint_Log_Level;

typedef i64 Mint_Log_Handle;

void mint_logger_init();
Mint_Log_Handle mint_logger_register(Mint_File_Handle* file, Mint_Log_Channel channel, Mint_Log_Level level, b8 enabled);
void mint_logger_shutdown();

void mint_log(Mint_Log_Handle log, const char* fmt, ...);

