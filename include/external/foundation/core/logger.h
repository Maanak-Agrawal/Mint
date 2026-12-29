#pragma once
#include "file_center/config.h"
#include "platform/file.h"
// here for `abort`
#include<stdlib.h>

/*
 *  Hierarchical file logger: default destination data/logs/mint.log.
 *  Two flags: bootloaded gates default writes; initialized gates policy APIs.
 *  Macros may log after bootload alone (before mint_logger_init).
 *  Format: custom %i/%u/%f/%p/%h/%c/%s/%sv — see util/to_string.h (not printf).
 */

/*
 *  ENGINE_* → mint_log(mint_default_logger(), MINT_LOG_ENGINE, LEVEL, …).
 *  ENGINE_ASSERT logs ERROR then abort() when expression is false.
 */
#define ENGINE_TRACE(...) (mint_log(mint_default_logger(), MINT_LOG_ENGINE, MINT_LOG_TRACE, __FILE__, __VA_ARGS__))
#define ENGINE_DEBUG(...) (mint_log(mint_default_logger(), MINT_LOG_ENGINE, MINT_LOG_DEBUG, __FILE__, __VA_ARGS__))
#define ENGINE_INFO(...) (mint_log(mint_default_logger(), MINT_LOG_ENGINE, MINT_LOG_INFO, __FILE__, __VA_ARGS__))
#define ENGINE_WARNING(...) (mint_log(mint_default_logger(), MINT_LOG_ENGINE, MINT_LOG_WARN, __FILE__, __VA_ARGS__))
#define ENGINE_ERROR(...) do { mint_log(mint_default_logger(), MINT_LOG_ENGINE, MINT_LOG_ERROR, __FILE__, __VA_ARGS__); mint_log_flush(); } while (false)
#define ENGINE_ASSERT(expression, ...) do { if (!(expression)) { ENGINE_ERROR(__VA_ARGS__); abort(); } } while(0)

/*
 *  MEMORY_* → MINT_LOG_MEMORY channel on the default destination.
 */
#define MEMORY_TRACE(...) (mint_log(mint_default_logger(), MINT_LOG_MEMORY, MINT_LOG_TRACE, __FILE__, __VA_ARGS__))
#define MEMORY_DEBUG(...) (mint_log(mint_default_logger(), MINT_LOG_MEMORY, MINT_LOG_DEBUG, __FILE__, __VA_ARGS__))
#define MEMORY_INFO(...) (mint_log(mint_default_logger(), MINT_LOG_MEMORY, MINT_LOG_INFO, __FILE__, __VA_ARGS__))
#define MEMORY_WARNING(...) (mint_log(mint_default_logger(), MINT_LOG_MEMORY, MINT_LOG_WARN, __FILE__, __VA_ARGS__))
#define MEMORY_ERROR(...) do { mint_log(mint_default_logger(), MINT_LOG_MEMORY, MINT_LOG_ERROR, __FILE__, __VA_ARGS__); mint_log_flush(); } while (false)
#define MEMORY_ASSERT(expression, ...) do { if (!(expression)) { MEMORY_ERROR(__VA_ARGS__); abort(); } } while(0)

/*
 *  DATASTRUCTURE_* → MINT_LOG_DATASTRUCTURE channel on the default destination.
 */
#define DATASTRUCTURE_TRACE(...) (mint_log(mint_default_logger(), MINT_LOG_DATASTRUCTURE, MINT_LOG_TRACE, __FILE__, __VA_ARGS__))
#define DATASTRUCTURE_DEBUG(...) (mint_log(mint_default_logger(), MINT_LOG_DATASTRUCTURE, MINT_LOG_DEBUG, __FILE__, __VA_ARGS__))
#define DATASTRUCTURE_INFO(...) (mint_log(mint_default_logger(), MINT_LOG_DATASTRUCTURE, MINT_LOG_INFO, __FILE__, __VA_ARGS__))
#define DATASTRUCTURE_WARNING(...) (mint_log(mint_default_logger(), MINT_LOG_DATASTRUCTURE, MINT_LOG_WARN, __FILE__, __VA_ARGS__))
#define DATASTRUCTURE_ERROR(...) do { mint_log(mint_default_logger(), MINT_LOG_DATASTRUCTURE, MINT_LOG_ERROR, __FILE__, __VA_ARGS__); mint_log_flush(); } while (false)
#define DATASTRUCTURE_ASSERT(expression, ...) do { if (!(expression)) { DATASTRUCTURE_ERROR(__VA_ARGS__); abort(); } } while(0)

/*
 *  Log subsystem channels. Graphics / File Center macros live in their own log.h.
 */
typedef enum
{
    MINT_LOG_ENGINE,
    MINT_LOG_GRAPHICS,
    MINT_LOG_MEMORY,
    MINT_LOG_DATASTRUCTURE,
    MINT_LOG_FILE_CENTER,
    MINT_LOG_WINDOW,
    MINT_LOG_INPUT,
    MINT_LOG_ECS,
    MINT_LOG_CHANNEL_COUNT
} Mint_Log_Channel;

/*
 *  Severity threshold. Levels numerically >= the configured level are accepted
 *  (TRACE=0 … ERROR=4). Default per channel at bootload is MINT_LOG_INFO.
 */
typedef enum
{
    MINT_LOG_TRACE  = 0,
    MINT_LOG_DEBUG  = 1,
    MINT_LOG_INFO   = 2,
    MINT_LOG_WARN   = 3,
    MINT_LOG_ERROR  = 4,
} Mint_Log_Level;

/*
 *  Index into the logger destination table. -1 means invalid / not found.
 */
typedef i64 Mint_Log_Handle;

/*
 *  Opens data/logs/mint.log (FILE_READ_WRITE), truncates, installs default
 *  destination (all channels enabled at INFO, log_limit=1000). Idempotent.
 *  Creates and sets up the worker thread so logs can be processed
 *  Does not create parent directories. Gates mint_default_logger() / early writes.
 */
void mint_logger_bootload();

/*
 *  Marks the logger initialized so policy APIs (register/set/enable/…) run.
 *  Not required for ENGINE_* macros after bootload alone.
 *  By default:
 *      Enables all channels and sets severity to be WARN.
 *      This is so that early returns (see graphics functions) can properly utilize the logger
 *  Default settings can be changed via `mint_logger_set_level` and/or `mint_logger_enable/disable_channel`
 */
void mint_logger_init(const char* config);

/*
 *  Clears initialized + bootloaded; closes the default file if valid
 *  Cleans up thread resources
 */
void mint_logger_shutdown();

/* Hotswaps the log config file to new version if needed. */
void mint_logger_hotswap();

/*
 *  Register an additional destination (requires mint_logger_init).
 *  Returns existing handle if `file` is already registered; else a new index.
 *  Returns -1 if not initialized. Multi-file capacity is currently limited (to 1, the default file that is bootloaded).
 */
Mint_Log_Handle mint_logger_register_file(Mint_File_Handle* file);

/*
 *  Enable `channel` on one destination and set its level threshold, from a config..
 *  No-op if not initialized. Handle must be a valid destination index.
 *  Asserts config != NULL (abort on NULL)
 *
 *  Expected keys:
 *  "logging": <bool>, // true/false
 *  "log_level": <string> // Choose one: "trace", "debug", "info", "warning", "error"
 */
void mint_logger_register_channel_config(Mint_Log_Handle logger, Mint_Log_Channel channel, Config* config);

/*
 *  Enable `channel` on one destination and set its level threshold.
 *  No-op if not initialized. Handle must be a valid destination index.
 */
void mint_logger_register_channel(Mint_Log_Handle logger, Mint_Log_Channel channel, const char* level);

/*
 *  Updates settings for `channel` on all destinations.
 *  No-op if not initialized.
 *  Asserts config != NULL (abort on NULL)
 *
 *  Expected keys:
 *  "logging": <bool>, // true/false
 *  "log_level": <string> // Choose one: "trace", "debug", "info", "warning", "error"
 *
 */
void mint_logger_update_channel_config(Mint_Log_Channel channel, Config* config);

/*
 *  Set `channel` level (and enable it) on every destination. No-op if !initialized.
 */
void mint_logger_set_level(Mint_Log_Channel channel, const char* level);

/*
 *  Disable `channel` on every destination. No-op if !initialized.
 */
void mint_logger_disable_channel(Mint_Log_Channel channel);

/*
 *  Enable `channel` on every destination (level unchanged). No-op if !initialized.
 */
void mint_logger_enable_channel(Mint_Log_Channel channel);

/*
 *  Cap accepted mint_log calls for one destination (0 = unlimited).
 *  Clamped to max_log_entries (100000). Trims on next file write
 *  No-op if !initialized.
 */
void mint_log_set_limit(Mint_Log_Handle log, u64 log_limit);

/*
 *  Find handle for a previously registered file pointer. -1 if missing / !init.
 */
Mint_Log_Handle mint_find_log(Mint_File_Handle* file);

/*
 *  Handle 0 after bootload; -1 otherwise. Used by ENGINE_*, MEMORY_*, and related macros.
 */
Mint_Log_Handle mint_default_logger();

/*
 *  Write one log line to destination `log` if channel enabled and level ok.
 *  Drop-oldest while at log_limit. Prefix: wall date + [CHANNEL] + [LEVEL].
 *  Specifiers: %i i64, %u u64, %f f64, %p void*, %h u64, %c char*, %s String, %sv String_View, %v2 Vec2, %v3 Vec3, %gr Rectangle_Geometry, %gc Circle_Geometry, %ec Component Enum
 *  Does not check file->valid. NULL %c/%s is undefined.
 *  args;
 *      file - should be passed via __FILE__ (used when determining whether source overrides are relevant)
 */
void mint_log(Mint_Log_Handle log, Mint_Log_Channel channel, Mint_Log_Level level, const char* file, const char* fmt, ...);

/*
    Fast-forwards the internal logging queue to instantly write to file.
    Trades more precise logging (instantaneous) for performance
*/
void mint_log_flush();

void logger_thread_fn(void* user_data);
