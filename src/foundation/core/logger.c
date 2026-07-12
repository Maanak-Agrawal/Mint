#include<stdarg.h>
#include <stdint.h>
#include<string.h>
#include"platform/time.h"
#include"core/types.h"
#include"platform/file.h"
#include"core/logger.h"
#include"core/memory.h"
#include"data_structures/string.h"

static Mint_File_Handle g_mint_log;

void mint_logger_init()
{
    g_mint_log = file_open("data/logs/mint.log", FILE_READ_WRITE);
    file_truncate(g_mint_log, 0);
    mint_log("Initialized Logger");
}

void mint_logger_shutdown()
{
    file_close(&g_mint_log);
}

u64 uint_str(char* buffer, u64 val)
{
    char temp[32];
    u64 digit_count = 0;

    if (val == 0)
    {
        buffer[0] = '0';
        buffer[1] = '\0';
        return 1;
    }

    while (val > 0)
    {
        temp[digit_count++] = (char)('0' + (val % 10));
        val /= 10;
    }

    for (u64 i = 0; i < digit_count; i++)
    {
        buffer[i] = temp[digit_count - i - 1];
    }

    buffer[digit_count] = '\0';
    return digit_count;
}

u64 int_str(char* buffer, i64 val)
{
    if (val >= 0)
    {
        return uint_str(buffer, (u64)val);
    }

    buffer[0] = '-';
    u64 magnitude = ~(u64)val+1;

    return 1 + uint_str(buffer+1, magnitude);
}

u64 float_str(char* buffer, f64 val)
{
    u64 index = 0;
    if (val < 0.0)
    {
        buffer[index++] = '-';
        val = -val;
    }

    u64 whole = (u64)(val);
    f64 fraction = (val)-(f64)(whole);
    // 6 decimal rounding
    u64 decimal = (u64)((fraction * 1000000.0f) + 0.5);
    if (decimal >= 1000000)
    {
        whole++;
        decimal = 0;
    }
    index += uint_str(buffer+index, whole);
    buffer[index++] = '.';

    char temp[6];
    for (u8 i = 6; i > 0; i--)
    {
        temp[i] = (char)('0'+(decimal%10));
        decimal /= 10;
    }

    for (u8 i = 0; i < 6; i++)
    {
        buffer[index++] = temp[i];
    }

    buffer[index] = '\0';
    return index;
}

// Only going to support unsigned ints because hex on anything but ptrs is unnecessary from my knowledge
// Also automatically aligns the hex to 16 digits.
u64 hex_str(char* buffer, u64 hex)
{
    const char digits[] = {
        '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'
    };

    char temp[16];
    for (u8 i = 0; i < 16; i++)
    {
        temp[i] = '0';
    }
    if (hex == 0)
    {
        buffer[0] = '0';
        buffer[1] = 'x';
        buffer[2] = '0';
        buffer[3] = '\0';
        return 3;
    }

    u64 index = 15;
    while(hex > 0)
    {
        temp[index--]= digits[hex & 0xF];
        hex >>= 4;
    }

    buffer[0] = '0';
    buffer[1] = 'x';
    for (u8 i = 0; i < 16; i++)
    {
        buffer[i + 2] = temp[i];
    }
    buffer[18] = '\0';
    return 18;
}

u64 char_str(char* buffer, char* chars)
{
    u64 length = strlen(chars);
    memcpy(buffer, chars, length);
    return length;
}

u64 date_str(char* buffer, Mint_Date_Time date)
{
    char temp_buff[8];
    u64 cur = 1;
    buffer[0] = '[';
    u64 length = uint_str(temp_buff, (u64)date.year);
    for (u64 i = 0; i < length; i++)
    {
        buffer[cur + i] = temp_buff[i];
    }
    cur += length;
    buffer[cur++] = '-';
    length = uint_str(temp_buff, (u64)date.month);
    if (length == 1) { buffer[cur++] = '0'; }
    for (u64 i = 0; i < length; i++)
    {
        buffer[cur + i] = temp_buff[i];
    }
    cur += length;
    buffer[cur++] = '-';
    length = uint_str(temp_buff, (u64)date.day);
    if (length == 1) { buffer[cur++] = '0'; }
    for (u64 i = 0; i < length; i++)
    {
        buffer[cur + i] = temp_buff[i];
    }
    cur += length;
    buffer[cur++] = ' ';

    length = uint_str(temp_buff, (u64)date.hour);
    if (length == 1) { buffer[cur++] = '0'; }
    for (u64 i = 0; i < length; i++)
    {
        buffer[cur + i] = temp_buff[i];
    }
    cur += length;
    buffer[cur++] = ':';
    length = uint_str(temp_buff, (u64)date.minute);
    if (length == 1) { buffer[cur++] = '0'; }
    for (u64 i = 0; i < length; i++)
    {
        buffer[cur + i] = temp_buff[i];
    }
    cur += length;
    buffer[cur++] = ':';
    length = uint_str(temp_buff, (u64)date.second);
    if (length == 1) { buffer[cur++] = '0'; }
    for (u64 i = 0; i < length; i++)
    {
        buffer[cur + i] = temp_buff[i];
    }
    cur += length;
    buffer[cur++] = ']';
    buffer[cur] = '\0';
    return cur;
}

u64 string_view_str(char* buffer, String_View string)
{
    memcpy(buffer, string.chars, string.length);
    return string.length;
}

u64 string_str(char* buffer, String string)
{
    memcpy(buffer, string.chars, string.length);
    return string.length;
}

void mint_log(const char* format, ...)
{
    // make a big buffer for the end string:
    char buffer[KB(20)];
    u64 cur = 0; // Current index we are at in the buffer
    char temp[KB(5)]; // temp buffer passed into str functions
    u64 length; // Length of generated string

    // add time in front of the format string
    cur += date_str(buffer, time_to_date(time_now_wall()));
    // also add in a space before the actual stuff:
    buffer[cur] = ' ';
    cur++; 

    // initialize parameter stuff to use variadic func (don't totally understand how it works)
    va_list args;
    va_start(args, format);

    // iterate through format string:
    while (*format)
    {
        // Check for formatting options:
        if (*format == '%')
        {
            format++;
            switch(*format)
            {
                case 'i':
                    length = int_str(temp, va_arg(args, i64));
                    break;
                case 'u':
                    length = uint_str(temp, va_arg(args, u64));
                    break;
                case 'f':
                    length = float_str(temp, va_arg(args, f64));
                    break;
                case 'p':
                {
                    void* ptr = va_arg(args, void*);
                    length = hex_str(temp, (uintptr_t)(ptr));
                    break;
                }
                case 'h':
                    length = hex_str(temp, va_arg(args, u64)); 
                    break;
                case 'c':
                    length = char_str(temp, va_arg(args, char*));
                    break;
                case 's':
                    format++;
                    switch (*format)
                    {
                        case 'v':
                            length = string_view_str(temp, va_arg(args, String_View));
                            break;
                        default:
                            length = string_str(temp, va_arg(args, String));
                            format--;
                            break;
                    }
                    break;
                default:
                    length = 0;
                    break;
            }

            // write temp buffer into permanent buffer:
            for (u64 i = 0; i < length; i++)
            {
                buffer[cur + i] = temp[i];
            }
            cur += length;
        }
        else if (*format == '\t')
        {
            for (u16 i = 0; i < 6; i++)
            {
                buffer[cur++] = '\t';
            }
        }
        else
        {
            buffer[cur] = *format;
            cur++;
        }
        format++;
    }

    // add a new line at the very end:
    buffer[cur++] = '\n';
    file_write(g_mint_log, (void*)(buffer), cur); 

    va_end(args);
}



