#include"core/logger.h"
#include"core/types.h"
#include"platform/time.h"
#include"platform/file.h"
#include"util/to_string.h"
#include"data_structures/string.h"
#include<stdarg.h>

// Helpers for log code
void copy_str(char* buffer, u64 offset, String_View sv)
{
    for (u64 i = 0; i < sv.length; i++)
    {
        buffer[offset + i] = sv.chars[i];
    }
}
#define write_to_buff(buff, offset, str) do { copy_str((buff), (offset), (str)); (offset) += (str).length; } while(0)

// This is FOR NOW just going to be engine only. Wed have a second 'client' version using dynamic arrays
// because mint cant determine the exact number of channels a file is using. This is safe for client
// side because we can make the assumption that all subsystems have been initialized properly :)
#define num_channels 4

typedef struct
{
    Mint_File_Handle*   file;
    b8                  enabled_channels[num_channels];
    Mint_Log_Level      channel_levels[num_channels];
    b8                  enabled;
    u64                 logs_written;
    u64                 log_limit;
} Mint_Logger;

#define num_log_files 1
#define default_log_f "data/logs/mint.log"

// This is temporarily used during bootloading, but should be removed after we load file center
static Mint_File_Handle def_log_f;
static Mint_Logger logs[num_log_files];
static u32 cur_log_idx;
static b8 bootloaded;
static b8 initialized;

// Callable functions
void mint_logger_bootload()
{
    bootloaded = true;

    def_log_f = file_open(default_log_f, FILE_WRITE);
    logs[cur_log_idx++] = (Mint_Logger){
        .file = &def_log_f,
        .channel_levels = {
            [MINT_LOG_ENGINE] = true,
            [MINT_LOG_MEMORY] = true,
            [MINT_LOG_DATASTRUCTURE] = true,
        },
        .enabled_channels = {
            [MINT_LOG_ENGINE] = MINT_LOG_INFO,
            [MINT_LOG_MEMORY] = MINT_LOG_INFO,
            [MINT_LOG_DATASTRUCTURE] = MINT_LOG_INFO,
        },
        .enabled = true,
        .logs_written = 0,
        .log_limit = 1000
    };
}

// Finish initialization process in the future
void mint_logger_init()
{}

void mint_logger_shutdown()
{
    initialized = false;
}

Mint_Log_Handle mint_logger_register_file(Mint_File_Handle* file)
{
    if (!initialized)
    {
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
        .log_limit = 1000
    };
    return cur_log_idx++;
}

void mint_logger_register_channel(Mint_Log_Handle logger, Mint_Log_Channel channel, Mint_Log_Level level)
{
    if (!initialized)
    {
        return;
    }
    Mint_Logger* view = &logs[logger];
    view->enabled_channels[channel] = true;
    view->channel_levels[channel] = level;
}

void mint_logger_set_level(Mint_Log_Channel channel, Mint_Log_Level level)
{
    if (!initialized)
    {
        return;
    }
    for (u32 i = 0; i < num_log_files; i++)
    {
        if (logs[i].enabled_channels[channel])
        {
            logs[i].enabled_channels[channel] = true;
            logs[i].channel_levels[channel] = level;
        }
    }
}

void mint_logger_disable_channel(Mint_Log_Channel channel)
{
    if (!initialized)
    {
        return;
    }
    for (u32 i = 0; i < num_log_files; i++)
    {
        if (logs[i].enabled_channels[channel])
        {
            logs[i].enabled_channels[channel] = false;
        }
    }
}

void mint_logger_enable_channel(Mint_Log_Channel channel)
{
    if (!initialized)
    {
        return;
    }
    for (u32 i = 0; i < num_log_files; i++)
    {
        if (logs[i].enabled_channels[channel])
        {
            logs[i].enabled_channels[channel] = true;
        }
    }
}

Mint_Log_Handle mint_find_log(Mint_File_Handle* file)
{
    if (!initialized)
    {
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

Mint_Log_Handle mint_log_default()
{
    if (bootloaded)
    {
        return 0;
    }
    return -1;
}

void mint_log(Mint_Log_Handle log, Mint_Log_Channel channel, Mint_Log_Level level, const char* fmt, ...)
{
    if (!initialized && (log != 0 && !bootloaded))
    {
        return;
    }

    Mint_Logger* view = &logs[log];
    if (!view->enabled || !view->enabled_channels[channel] || view->channel_levels[channel] > level)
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
                temp_string = string_view(va_arg(args, char*));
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
            default:
                temp_string = (String_View){0};
                break;
        }

        write_to_buff(buffer, offset, temp_string);
        fmt++;
    }

    buffer[offset++] = '\n';
    file_write(*view->file, buffer, offset);
    va_end(args);
}
