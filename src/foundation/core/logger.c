#include"core/logger.h"
#include "ECS/entity_registry.h"
#include "core/memory.h"
#include "core/memory_context.h"
#include "allocators/arena.h"
#include"core/types.h"
#include "data_structures/buffer.h"
#include "data_structures/hashmap.h"
#include"file_center/config.h"
#include"file_center/file_center.h"
#include"file_center/hotswap/hotswap.h"
#include"platform/time.h"
#include"platform/file.h"
#include "util/path.h"
#include"util/to_string.h"
#include"data_structures/string.h"
#include<stdarg.h>
#include "platform/thread.h"

// Helpers for log code
static void copy_str(char* buffer, u64 offset, String_View sv)
{
    for (u64 i = 0; i < sv.length; i++)
    {
        buffer[offset + i] = sv.chars[i];
    }
}
#define write_to_buff(buff, offset, str) do { copy_str((buff), (offset), (str)); (offset) += (str).length; } while(0)

static Mint_Log_Level log_level_from_str(const char* str)
{
    const String_View trace_sv = string_view_from_cstr("trace");
    const String_View debug_sv = string_view_from_cstr("debug");
    const String_View info_sv = string_view_from_cstr("info");
    const String_View warning_sv = string_view_from_cstr("warning");
    const String_View error_sv = string_view_from_cstr("error");
    String_View in = string_view_from_cstr(str);

    if (string_view_equals(in, trace_sv))
    {
        return MINT_LOG_TRACE;
    }
    else if (string_view_equals(in, debug_sv))
    {
        return MINT_LOG_DEBUG;
    }
    else if (string_view_equals(in, info_sv))
    {
        return MINT_LOG_INFO;
    }
    else if (string_view_equals(in, warning_sv))
    {
        return MINT_LOG_WARN;
    }
    else if (string_view_equals(in, error_sv))
    {
        return MINT_LOG_ERROR;
    }

    return (Mint_Log_Level)-1;
}

// This is FOR NOW just going to be engine only. Wed have a second 'client' version using dynamic arrays
// because mint cant determine the exact number of channels a file is using. This is safe for client
// side because we can make the assumption that all subsystems have been initialized properly :)
// This is tricky because we have a static array for this, i think a build system that finds all the ".log" and sets this number would work in theory. Not too sure how this would work in practice though.
#define num_log_files 1
#define default_log_f "data/logs/mint.log"
#define max_queue_entries 255
#define max_log_entries 100000

typedef struct
{
    Mint_File_Handle*   file;
    b8                  enabled_channels[MINT_LOG_CHANNEL_COUNT];

    // File specific overrides ** Inaccesible from bootload; only available after init **
    Hashmap             channel_source_levels[MINT_LOG_CHANNEL_COUNT];
    Mint_Log_Level      channel_levels[MINT_LOG_CHANNEL_COUNT];

    b8                  enabled;
    u64                 logs_written;
    u64                 log_limit;

    // Ring of byte sizes for each accepted mint_log call (not physical lines).
    u64                 entry_bytes[max_log_entries];
    u32                 entry_head;
    u32                 entry_count;
} Mint_Logger;

typedef struct
{
    char memory[KB(20)];
    u16 memory_size; // how much memory is occupied in memory array
    Mint_Log_Handle logger;
} Log_Entry;

typedef struct
{
    Log_Entry logs[max_queue_entries];
    u16 queue_head;
    Mint_Mutex lock;
    Mint_Cond is_empty;
    Mint_Cond is_full;
    b8 running;
} Mint_Logging_Queue;

// This file will always be loaded and used for logging. It should be the only engine resource that does not file through the file center.
static Mint_File_Handle def_log_f;
// required because bootloading doesnt have access to memory_context resources.
static Mint_Thread booting_thread;
static Thread_Launch_Data booting_thread_launch;

static Mint_Logger logs[num_log_files];
static Mint_Logging_Queue log_queue;
static Mint_Thread* logger_thread;
static u32 cur_log_idx;
static b8 bootloaded;
static b8 initialized;
static b8 source_levels_initialized;
static Config* log_config;

// This feels out of place going in the logger; I think this should move to mint.c or something along those lines.
static String project_root;

// Callable functions
void mint_logger_bootload()
{
    if (bootloaded)
    {
        return;
    }
    bootloaded = true;

    def_log_f = file_open(default_log_f, FILE_READ_WRITE);
    file_truncate(def_log_f, 0);
    file_seek(def_log_f, 0, FILE_SEEK_BEGIN);
    logs[cur_log_idx++] = (Mint_Logger){
        .file = &def_log_f,
        .channel_source_levels = {0},
        .channel_levels = {
            [MINT_LOG_ENGINE] = MINT_LOG_INFO,
            [MINT_LOG_MEMORY] = MINT_LOG_INFO,
            [MINT_LOG_DATASTRUCTURE] = MINT_LOG_INFO,
            [MINT_LOG_FILE_CENTER] = MINT_LOG_INFO,
        },
        .enabled_channels = {
            [MINT_LOG_ENGINE] = true,
            [MINT_LOG_MEMORY] = true,
            [MINT_LOG_DATASTRUCTURE] = true,
            [MINT_LOG_FILE_CENTER] = true,
        },
        .enabled = true,
        .logs_written = 0,
        .log_limit = 1000,
        .entry_head = 0,
        .entry_count = 0,
    };

    mutex_init(&log_queue.lock);
    cond_init(&log_queue.is_empty);
    cond_init(&log_queue.is_full);
    log_queue.running = true;
    thread_create_into(&booting_thread, &booting_thread_launch, logger_thread_fn, NULL);
    logger_thread = &booting_thread;
}

void mint_logger_init(const char* config)
{
    if (!bootloaded) { mint_logger_bootload(); }
    initialized = true;
    for (u8 i = 0; i < MINT_LOG_CHANNEL_COUNT; i++)
    {
        logs[0].channel_source_levels[i] = hmap_create(String_View, Mint_Log_Level, Hashmap_Owned, hash_path, path_view_equals);
    }

    for (u8 i = 0; i < MINT_LOG_CHANNEL_COUNT; i++)
    {
        mint_logger_set_level(i, "warning");
    }

    log_config = fc_config_load(config);
    if (log_config != NULL)
    {
        project_root = path_normalize(config_get_string(log_config, "mint_root"));
        Config* channel_config = config_get_object(log_config, "engine");
        mint_logger_register_channel_config(0, MINT_LOG_ENGINE, channel_config);
        config_destroy(channel_config, false, false);

        channel_config = config_get_object(log_config, "memory");
        mint_logger_register_channel_config(0, MINT_LOG_MEMORY, channel_config);
        config_destroy(channel_config, false, false);

        channel_config = config_get_object(log_config, "data_structures");
        mint_logger_register_channel_config(0, MINT_LOG_DATASTRUCTURE, channel_config);
        config_destroy(channel_config, false, false);

        channel_config = config_get_object(log_config, "file_center");
        mint_logger_register_channel_config(0, MINT_LOG_FILE_CENTER, channel_config);
        config_destroy(channel_config, false, false);

        logs[0].log_limit = config_get_u64(log_config, "log_limit");

        #ifdef MINT_ENABLE_HOT_RELOAD

            String_View config_path = string_view_from_cstr(config);
            hotswap_register(&config_path, ASSET_TYPE_CONFIG);

        #endif
    }
    source_levels_initialized = true;
}

void mint_logger_shutdown()
{
    mint_log_flush();
    mutex_lock(&log_queue.lock);
    log_queue.running = false;
    mutex_unlock(&log_queue.lock);
    thread_join(logger_thread);
    thread_destroy(logger_thread);
    mutex_destroy(&log_queue.lock);
    cond_destroy(&log_queue.is_empty);
    cond_destroy(&log_queue.is_full);

    source_levels_initialized = false;
    if (initialized)
    {
        for (u8 i = 0; i < cur_log_idx; i++)
        {
            for (u8 j = 0; j < MINT_LOG_CHANNEL_COUNT; j++)
            {
                hashmap_destroy(&logs[i].channel_source_levels[j]);
            }
        }
        string_destroy(&project_root);
    }

    initialized = false;
    bootloaded = false;
    if (def_log_f.valid) { file_close(&def_log_f); }
    cur_log_idx = 0;
}

void mint_logger_hotswap()
{
    if (!initialized)
    {
        ENGINE_WARNING("mint_logger_hotswap: logger not initialized yet.");
        return;
    }

    if (log_config == NULL || !log_config->dirty)
    {
        return;
    }
    ENGINE_INFO("reloading logger config");
    log_config->dirty = false;

    // destroy old normalized path before re-loading
    string_destroy(&project_root);
    project_root = path_normalize(config_get_string(log_config, "mint_root"));

    Config* channel_config = config_get_object(log_config, "engine");
    mint_logger_update_channel_config(MINT_LOG_ENGINE, channel_config);
    config_destroy(channel_config, false, false);

    channel_config = config_get_object(log_config, "memory");
    mint_logger_update_channel_config(MINT_LOG_MEMORY, channel_config);
    config_destroy(channel_config, false, false);

    channel_config = config_get_object(log_config, "data_structures");
    mint_logger_update_channel_config(MINT_LOG_DATASTRUCTURE, channel_config);
    config_destroy(channel_config, false, false);

    channel_config = config_get_object(log_config, "file_center");
    mint_logger_update_channel_config(MINT_LOG_FILE_CENTER, channel_config);
    config_destroy(channel_config, false, false);

    for (u8 i = 0; i < num_log_files; i++)
    {
        logs[i].log_limit = config_get_u64(log_config, "log_limit");
    }
}

Mint_Log_Handle mint_logger_register_file(Mint_File_Handle* file)
{
    if (!initialized)
    {
        ENGINE_WARNING("mint_logger_register_file: logger not initialized yet.");
        return -1;
    }

    for (u32 i = 0; i < num_log_files; i++)
    {
        if (logs[i].file == file)
        {
            return i;
        }
    }

    logs[cur_log_idx] = (Mint_Logger){
        .file = &def_log_f,
        .channel_levels = {0},
        .enabled_channels = {0},
        .enabled = true,
        .logs_written = 0,
        .log_limit = 1000,
        .entry_head = 0,
        .entry_count = 0,
    };
    for (u8 i = 0; i < MINT_LOG_CHANNEL_COUNT; i++)
    {
        logs[cur_log_idx].channel_source_levels[i] = hmap_create(String_View, Mint_Log_Level, Hashmap_Owned, hash_path, path_view_equals);
    }
    return cur_log_idx++;
}

static void config_parse_sources(Mint_Log_Handle* loggers, u8 log_count, Mint_Log_Channel channel, Config* config)
{
    for (u8 j = 0; j < log_count; j++)
    {
        Mint_Logger* view = &logs[loggers[j]];
        hashmap_clear(&view->channel_source_levels[channel]);
    }
    // Parse sources
    u64 mark = memory_context.scratch_arena->pos;
    Array* relatives = config_get_string_array(config, "search_directories");

    Array* sources = config_get_string_array(config, "source_levels");
    String* normalized_sources = arallocate_n(memory_context.scratch_arena, String, sources->length, MINT_ALLOCATION_NONE);
    Mint_Log_Level* source_severity = arallocate_n(memory_context.scratch_arena, Mint_Log_Level, sources->length, MINT_ALLOCATION_NONE);
    u64* depths = arallocate_n(memory_context.scratch_arena, u64, sources->length, MINT_ALLOCATION_ZERO);

    // search through and find depths:
    for (u64 i = 0; i < sources->length; i++)
    {
        String_View* path = array_get(sources, i);
        u64 delim_idx = string_view_indexof(*path, "|");
        source_severity[i] = log_level_from_str(path->chars + delim_idx + 1);
        path->length -= path->length - delim_idx;
        normalized_sources[i] = path_normalize(*path);
        for (u64 j = 0; j < normalized_sources[i].length; j++)
        {
            if (normalized_sources[i].chars[j] == '/')
            {
                depths[i]++;
            }
        }

        if (normalized_sources[i].length > 0 && normalized_sources[i].chars[normalized_sources[i].length - 1] != '/')
        {
            depths[i]++;
        }
        ENGINE_TRACE("Source rule: %s | Severity: %u | Depth: %u", normalized_sources[i], source_severity[i], depths[i]);
    }


    // find min depth, add, go next
    for (u64 i = 0; i < sources->length; i++)
    {
        u64 cur_min = (u64)(-1);
        u64 min_idx = (u64)(-1);
        for (u64 j = 0; j < sources->length; j++)
        {
            if (depths[j] < cur_min)
            {
                min_idx = j;
                cur_min = depths[j];
            }
        }
        if (min_idx == (u64)(-1))
        {
            break;
        }
        depths[min_idx] = (u64)(-1);
        ENGINE_TRACE("Processing source rule: %s | Severity: %u", normalized_sources[min_idx], source_severity[min_idx]);

        // construct actual path to search for:
        for (u64 i = 0; i < relatives->length; i++)
        {
            String_View* path = array_get(relatives, i);
            String normalized_relative = path_normalize(*path);
            String builder = string_create("");

            path_append(&builder, string_view(&project_root));
            path_append(&builder, string_view(&normalized_relative));
            path_append(&builder, string_view(&normalized_sources[min_idx]));
            ENGINE_TRACE("Searching: %s", builder);

            File_Info info = file_info(builder.chars);
            if (info.is_directory)
            {
                ENGINE_TRACE("TEST");
                const char** files = files_in_dir(builder.chars, true);
                for (u64 i = 0; i < buffer_length(files); i++)
                {
                    String_View* source = string_intern(files[i]);
                    ENGINE_TRACE("Putting file: %sv", *source);
                    for (u8 j = 0; j < log_count; j++)
                    {
                        Mint_Logger* view = &logs[loggers[j]];
                        hashmap_put(&view->channel_source_levels[channel], source, &source_severity[min_idx], NULL);
                        ENGINE_TRACE("(logger %u) Registered source: %c | Severity: %u", j, files[i], source_severity[min_idx]);
                    }

                    freelist_free(memory_context.persistent_heap, (u8*)(files[i]));
                }
                buffer_destroy(files);
            }
            else
            {
                if (info.exists)
                {
                    String_View* source = string_intern(builder.chars);
                    for (u8 j = 0; j < log_count; j++)
                    {
                        Mint_Logger* view = &logs[loggers[j]];
                        hashmap_put(&view->channel_source_levels[channel], source, &source_severity[min_idx], NULL);
                        ENGINE_TRACE("(logger %u) Registered source: %s | Severity: %u", j, builder, source_severity[min_idx]);
                    }
                }
            }

            string_destroy(&builder);
            string_destroy(&normalized_relative);
        }
        string_destroy(&normalized_sources[min_idx]);
    }

    arena_popto(memory_context.scratch_arena, mark);
    array_destroy(sources);
    array_destroy(relatives);
}

void mint_logger_register_channel_config(Mint_Log_Handle logger, Mint_Log_Channel channel, Config* config)
{
    if (!initialized)
    {
        ENGINE_WARNING("mint_logger_register_channel_config: logger not initialized yet");
        return;
    }
    ENGINE_ASSERT(config != NULL, "mint_logger_register_channel_config: bad args; config=%p", config);

    Mint_Logger* view = &logs[logger];
    view->enabled_channels[channel] = config_get_bool(config, "logging");
    view->channel_levels[channel] = log_level_from_str(config_get_string(config, "log_level").chars);
    config_parse_sources(&logger, 1, channel, config);
}

void mint_logger_register_channel(Mint_Log_Handle logger, Mint_Log_Channel channel, const char* level)
{
    if (!initialized)
    {
        ENGINE_WARNING("mint_logger_register_channel: logger not initialized yet.");
        return;
    }
    Mint_Logger* view = &logs[logger];
    view->enabled_channels[channel] = true;
    view->channel_levels[channel] = log_level_from_str(level);
}

void mint_logger_update_channel_config(Mint_Log_Channel channel, Config* config)
{
    if (!initialized)
    {
        ENGINE_WARNING("mint_logger_register_channel_config: logger not initialized yet");
        return;
    }
    ENGINE_ASSERT(config != NULL, "mint_logger_register_channel_config: bad args; config=%p", config);

    if (config_get_bool(config, "logging"))
    {
        mint_logger_set_level(channel, config_get_string(config, "log_level").chars);
    }
    else
    {
        mint_logger_disable_channel(channel);
    }
    u64 mark = memory_context.scratch_arena->pos;
    Mint_Log_Handle* loggers = arallocate_n(memory_context.scratch_arena, Mint_Log_Handle, num_log_files, MINT_ALLOCATION_ZERO);
    for (u8 i = 0; i < num_log_files; i++) { loggers[i] = i; }
    config_parse_sources(loggers, num_log_files, channel, config);
    arena_popto(memory_context.scratch_arena, mark);
}


void mint_logger_set_level(Mint_Log_Channel channel, const char* level)
{
    if (!initialized)
    {
        ENGINE_WARNING("mint_logger_set_level: logger not initialized yet.");
        return;
    }
    for (u32 i = 0; i < num_log_files; i++)
    {
        logs[i].enabled_channels[channel] = true;
        logs[i].channel_levels[channel] = log_level_from_str(level);
    }
}

void mint_logger_disable_channel(Mint_Log_Channel channel)
{
    if (!initialized)
    {
        ENGINE_WARNING("mint_logger_disable_channel: logger not initialized yet.");
        return;
    }
    for (u32 i = 0; i < num_log_files; i++)
    {
        logs[i].enabled_channels[channel] = false;
    }
}

void mint_logger_enable_channel(Mint_Log_Channel channel)
{
    if (!initialized)
    {
        ENGINE_WARNING("mint_logger_enable_channel: logger not initialized yet.");
        return;
    }
    for (u32 i = 0; i < num_log_files; i++)
    {
        logs[i].enabled_channels[channel] = true;
    }
}

Mint_Log_Handle mint_find_logger(Mint_File_Handle* file)
{
    if (!initialized)
    {
        ENGINE_WARNING("mint_find_log: logger not initialized yet.");
        return -1;
    }
    for (u32 i = 0; i < num_log_files; i++)
    {
        if (logs[i].file == file)
        {
            return i;
        }
    }
    return -1;
}

Mint_Log_Handle mint_default_logger()
{
    if (bootloaded)
    {
        return 0;
    }
    return -1;
}

void mint_log_set_limit(Mint_Log_Handle log, u64 log_limit)
{
    if (!initialized)
    {
        ENGINE_WARNING("mint_log_set_limit: logger not initialized yet.");
        return;
    }
    if (log_limit > max_log_entries)
    {
        log_limit = max_log_entries;
    }
    logs[log].log_limit = log_limit;
}

void mint_log(Mint_Log_Handle log, Mint_Log_Channel channel, Mint_Log_Level level, const char* file, const char* fmt, ...)
{
    if (!initialized && (log != 0 && !bootloaded))
    {
        return;
    }

    Mint_Logger* view = &logs[log];
    if (!view->enabled || view->file == NULL || !view->enabled_channels[channel])
    {
        return;
    }

    Mint_Log_Level effective_level = view->channel_levels[channel];
    if (source_levels_initialized)
    {
        String_View file_sv = string_view_from_cstr(file);
        Mint_Log_Level* source_level = hashmap_get(&view->channel_source_levels[channel], &file_sv);
        if (source_level)
        {
            effective_level = *source_level;
        }
    }
    if (effective_level > level)
    {
        return;
    }

    char buffer[KB(20)];
    char parse_memory[KB(5)];

    u64 offset = 0;

    String_View temp_string = date_str(parse_memory, time_to_date(time_now_wall()));
    write_to_buff(buffer, offset, temp_string);
    buffer[offset++] = ' ';

    temp_string = log_channel_to_str(channel);
    write_to_buff(buffer, offset, temp_string);
    buffer[offset++] = ' ';

    temp_string = log_level_to_str(level);
    write_to_buff(buffer, offset, temp_string);
    buffer[offset++] = ' ';

    va_list args;
    va_start(args, fmt);

    while (*fmt)
    {
        if (*fmt != '%')
        {
            buffer[offset++] = *fmt;
            fmt++;
            continue;
        }

        fmt++;
        switch(*fmt)
        {
            case 'i':
                temp_string = int_str(parse_memory, va_arg(args, i64));
                break;
            case 'u':
                temp_string = uint_str(parse_memory, va_arg(args, u64));
                break;
            case 'f':
                temp_string = float_str(parse_memory, va_arg(args, f64));
                break;
            case 'p':
            {
                void* ptr = va_arg(args, void*);
                temp_string = hex_str(parse_memory, (uintptr_t)(ptr));
                break;
            }
            case 'h':
                temp_string = hex_str(parse_memory,va_arg(args, u64));
                break;
            case 'c':
                temp_string = string_view_from_cstr(va_arg(args, char*));
                break;
            case 's':
                fmt++;
                switch (*fmt)
                {
                    case 'v':
                        temp_string = va_arg(args, String_View);
                        break;
                    default:
                    {
                        String temp = va_arg(args, String);
                        temp_string = string_view(&temp);
                        fmt--;
                        break;
                    }
                }
                break;
            case 'v':
                fmt++;
                switch (*fmt)
                {
                    case '2':
                        temp_string = vec2_str(parse_memory, va_arg(args, Vec2));
                        break;
                    case '3':
                        temp_string = vec3_str(parse_memory, va_arg(args, Vec3));
                        break;
                    default:
                        fmt--;
                        temp_string = (String_View){0};
                        break;
                }
                break;
            case 'g':
                fmt++;
                switch (*fmt)
                {
                    case 'r':
                        temp_string = rect_str(parse_memory, va_arg(args, Rectangle_Geometry));
                        break;
                    case 'c':
                        temp_string = circle_str(parse_memory, va_arg(args, Circle_Geometry));
                        break;
                    default:
                        fmt--;
                        temp_string = (String_View){0};
                        break;
                }
                break;
            case 'e':
                fmt++;
                switch(*fmt)
                {
                    case 'c':
                        temp_string = mint_component_to_str(va_arg(args, Mint_Components));
                        break;
                    default:
                        fmt--;
                        temp_string = (String_View){0};
                        break;
                }
                break;
            default:
                temp_string = (String_View){0};
                break;
        }

        write_to_buff(buffer, offset, temp_string);
        fmt++;
    }

    buffer[offset++] = '\n';

    Log_Entry entry = {
        .logger = log,
        .memory_size = offset
    };
    if (entry.memory_size == 0)
    {
        ENGINE_WARNING("mint_log: Attempted to process empty log message.");
        return;
    }
    memcpy(entry.memory, buffer, offset);

    mutex_lock(&log_queue.lock);
    while (log_queue.queue_head == max_queue_entries)
    {
        cond_signal(&log_queue.is_full);
        cond_wait(&log_queue.is_empty, &log_queue.lock);
    }

    log_queue.logs[log_queue.queue_head] = entry;
    log_queue.queue_head++;

    mutex_unlock(&log_queue.lock);
}

void mint_log_flush()
{
    mutex_lock(&log_queue.lock);
    while (log_queue.queue_head != 0)
    {
        cond_signal(&log_queue.is_full);
        cond_wait(&log_queue.is_empty, &log_queue.lock);
    }
    mutex_unlock(&log_queue.lock);
}

void logger_thread_fn(void* user_data)
{
    (void)user_data;

    char combined_buffer[num_log_files][KB(20)];
    u64 buffer_sizes[num_log_files];
    memset(combined_buffer, 0, sizeof(combined_buffer));
    memset(buffer_sizes, 0, sizeof(buffer_sizes));
 
    while (true)
    {
        mutex_lock(&log_queue.lock);
        if (!log_queue.running)
        {
            mutex_unlock(&log_queue.lock);
            break;
        }
        // wait until log is either full, or ~0.5 seconds:
        while (log_queue.queue_head == 0 && log_queue.running)
        {
            cond_timedwait(&log_queue.is_full, &log_queue.lock, 500);
        }

        // read & combine data, and then write.
        Mint_Logger* cur_logger = NULL;
        Mint_Log_Handle cur_handle = -1;
        for (u16 i = 0; i < log_queue.queue_head; i++)
        {
            Log_Entry* e = &log_queue.logs[i];
            if (cur_handle != e->logger)
            {
                cur_handle = e->logger;
                cur_logger = &logs[cur_handle];
            }
            if (buffer_sizes[cur_handle] + e->memory_size > KB(20))
            {
                file_seek(*cur_logger->file, 0, FILE_SEEK_END);
                file_write(*cur_logger->file, combined_buffer[cur_handle], buffer_sizes[cur_handle]);
                buffer_sizes[cur_handle] = 0;
            }

            memcpy(combined_buffer[cur_handle] + buffer_sizes[cur_handle], e->memory, e->memory_size);
            buffer_sizes[cur_handle] += e->memory_size;

            cur_logger->entry_bytes[cur_logger->entry_count++] = e->memory_size;
            cur_logger->logs_written++;

            // clear out the entry:
            *e = (Log_Entry){0};
        }

        log_queue.queue_head = 0;
        cond_signal(&log_queue.is_empty);
        mutex_unlock(&log_queue.lock);

        // read from combined buffers and write to the files.
        for (u64 i = 0; i < num_log_files; i++)
        {
            u64 size = buffer_sizes[i];
            cur_logger = &logs[i];
            if (cur_logger->log_limit != 0 && cur_logger->entry_count > cur_logger->log_limit)
            {
                u64 valid_start = cur_logger->entry_count - cur_logger->log_limit;
                u64 bytes_ignored = 0;
                u64 total_bytes = 0;

                // count how many bytes to ignore:
                for (u64 i = 0; i < cur_logger->entry_count; i++)
                {
                    if (i < valid_start)
                    {
                        bytes_ignored += cur_logger->entry_bytes[i];
                    }
                    total_bytes += cur_logger->entry_bytes[i];
                }

                // create a buffer big enough for the bytes we want to keep, and move to the start location
                char bytes[total_bytes - bytes_ignored];
                file_seek(*cur_logger->file, bytes_ignored, FILE_SEEK_BEGIN);
                // read the rest of the file in, truncate it, and then write back
                u64 read_len = total_bytes - bytes_ignored - size;
                file_read(*cur_logger->file, bytes, read_len);
                file_seek(*cur_logger->file, 0, FILE_SEEK_BEGIN);
                file_write(*cur_logger->file, bytes, read_len);
                file_truncate(*cur_logger->file, read_len);

                memmove(cur_logger->entry_bytes, cur_logger->entry_bytes + valid_start, (cur_logger->entry_count - valid_start) * sizeof(u64));
                cur_logger->entry_count -= valid_start;
            }


            // write the new data:
            if (size == 0)
            {
                continue;
            }
            file_seek(*cur_logger->file, 0, FILE_SEEK_END);
            file_write(*cur_logger->file, combined_buffer[i], size);
            file_flush(*cur_logger->file);
        }

        memset(combined_buffer, 0, sizeof(combined_buffer));
        memset(buffer_sizes, 0, sizeof(buffer_sizes));
    }
}

