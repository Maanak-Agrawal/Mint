#pragma once
#include<string.h>
#include"core/logger.h"
#include"core/types.h"
#include"platform/time.h"
#include"data_structures/string.h"

#ifndef scratch
#define scratch memory_context.scratch_arena
#endif



static inline String_View uint_str(char* memory, u64 val)
{
    u64 digit_count = 0;

    if (val == 0)
    {
        return string_view_from_cstr("0");
    }

    while (val > 0)
    {
        memory[digit_count++] = (char)('0' + (val % 10));
        val /= 10;
    }

    for (u64 i = 0; i < digit_count / 2; i++)
    {
        char temp_char = memory[i];
        memory[i] = memory[digit_count - i - 1];
        memory[digit_count - i - 1] = temp_char;
    }

    memory[digit_count] = '\0';

    return string_view_from_cstr(memory);
}

String_View int_str(char* memory, i64 val)
{
    if (val >= 0)
    {
        return uint_str(memory, (u64)val);
    }

    u64 magnitude = ~(u64)val + 1;

    memory[0] = '-';
    String_View number = uint_str(memory++, magnitude);
    number.chars--;
    number.length++;
    return number;
}

String_View float_str(char* memory, f64 val)
{
    u64 index = 0;
    if (val < 0.0)
    {
        memory[index++] = '-';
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

    String_View pre = uint_str(memory+index, whole);
    pre.chars--;
    pre.length++;

    String_View post = uint_str(memory+pre.length+2, fraction);

    // combine with decimal:
    memory[pre.length + 1] = '.';
    String_View combined = (String_View){
        .chars = memory,
        .length = pre.length + post.length + 1
    };
    return combined;
}

String_View hex_str(char* memory, u64 hex)
{
    const char digits[] = {
        '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'
    };

    if (hex == 0)
    {
        return string_view_from_cstr("0x00000000000000000");
    }

    memset(memory, 0, 18);
    u64 index = 15;
    while(hex > 0)
    {
        memory[index--]= digits[hex & 0xF];
        hex >>= 4;
    }
    memory[1] = 'x';
    return string_view_from_cstr(memory);
}

String_View log_channel_to_str(Mint_Log_Channel channel)
{
    switch (channel)
    {
        case MINT_LOG_GRAPHICS:
            return string_view_from_cstr("[GRAPHICS]");
        case MINT_LOG_DATASTRUCTURE:
            return string_view_from_cstr("[DATA-STRUCTURE]");
        case MINT_LOG_MEMORY:
            return string_view_from_cstr("[MEMORY]");
        default:
            return string_view_from_cstr("[UNKOWN]");
    }
}

String_View log_level_to_str(Mint_Log_Level level)
{
    switch (level)
    {
        case MINT_LOG_TRACE:
            return string_view_from_cstr("[TRACE]");
        case MINT_LOG_DEBUG:
            return string_view_from_cstr("[DEBUG]");
        case MINT_LOG_INFO:
            return string_view_from_cstr("[INFO]");
        case MINT_LOG_WARN:
            return string_view_from_cstr("[WARN]");
        case MINT_LOG_ERROR:
            return string_view_from_cstr("[DEBUG]");
        default:
            return string_view_from_cstr("[UNKNOWN]");
    }
}

String_View date_str(char* memory, Mint_Date_Time date)
{
    u64 cur = 1;
    memory[0] = '[';
    String_View year =  uint_str(memory, (u64)date.year);
    memory += year.length + 1;
    *memory = '-';
    memory += 1;

    String_View month =  uint_str(memory, (u64)date.month);
    memory += month.length + 1;
    *memory = '-';
    memory += 1;

    String_View day = uint_str(memory, (u64)date.day);
    memory += day.length + 1;
    *memory = '-';
    memory += 1;
    *memory = ' ';
    memory += 1;

    String_View hour = uint_str(memory, (u64)date.hour);
    memory += hour.length + 1;
    *memory = '.';
    memory += 1;

    String_View minute = uint_str(memory, (u64)date.minute);
    memory += minute.length + 1;
    *memory = '.';
    memory += 1;

    String_View second= uint_str(memory, (u64)date.second);
    memory += day.length + 1;
    *memory = ']';
    memory += 1;

    year.length = 17;
    year.chars--;
    return year;
}

