#pragma once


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

void mint_logger_init();
void mint_logger_shutdown();

void mint_log(const char* format, ...);
