#include<stdarg.h>
#include <stdint.h>
#include"util/to_string.h"
#include"platform/time.h"
#include"core/types.h"
#include"platform/file.h"
#include"core/logger.h"
#include"core/memory.h"
#include"data_structures/string.h"

typedef struct
{
    Mint_File_Handle* file;
    Mint_Log_Channel channel;
    Mint_Log_Level level;
    b8 enabled;
} Mint_Logger;

static Array* logs;
static Mint_File_Handle g_mint_log;


// Helper macros for log code
void copy_str(char* buffer, u64 offset, String_View sv)
{
    for (u64 i = 0; i < sv.length; i++)
    {
        buffer[offset + i] = sv.chars[i];
    }
}
#define write_to_buff(buff, offset, str) do { copy_str((buff), (offset), (str)); (offset) += (str).length; } while(0)

// External functions:
void mint_logger_init()
{
    logs = arr_create(Mint_Logger, Array_Value);
}

void mint_logger_shutdown()
{
    file_close(&g_mint_log);
}

Mint_Log_Handle mint_logger_register(Mint_File_Handle* file, Mint_Log_Channel channel, Mint_Log_Level level, b8 enabled)
{
    if (file->valid)
    {
        Mint_Logger logger = (Mint_Logger){
            .file = file,
            .channel = channel,
            .level = level,
            .enabled = enabled
        };
        array_push(logs, &logger);
        return logs->length - 1;
    }

    return -1;
}

void mint_log(Mint_Log_Handle log, const char* fmt, ...)
{
    Mint_Logger* logger = array_get(logs, log);
    if (!logger->enabled)
    {
        return;
    }
    char buffer[KB(20)];
    char parse_memory[KB(5)];

    u64 offset = 0;

    String_View temp_string = date_str(parse_memory, time_to_date(time_now_wall()));
    write_to_buff(buffer, offset, temp_string);
    buffer[offset++] = ' ';

    temp_string = log_channel_to_str(logger->channel);
    write_to_buff(buffer, offset, temp_string);
    buffer[offset++] = ' ';

    temp_string = log_level_to_str(logger->level);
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
    file_write(*logger->file, buffer, offset);
    va_end(args);
}

