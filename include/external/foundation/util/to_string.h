#pragma once
#include "ECS/entity_registry.h"
#include<string.h>
#include"core/logger.h"
#include"core/types.h"
#include"platform/time.h"
#include"data_structures/string.h"
#include"math/vec2.h"
#include"math/vec3.h"
#include"math/geometry/rectangle.h"
#include"math/geometry/circle.h"
/*
 *  Formatting helpers used by mint_log (and callers that need scratch text).
 *  Numeric / date helpers write into caller-provided `memory` and return a
 *  String_View into that buffer (NUL-terminated where noted).
 *  Caller must size `memory` large enough (u64 decimal ≤ 20 digits; hex uses 19).
 */

/*
 *  Alias for memory_context.scratch_arena when not already defined.
 */
#ifndef scratch
#define scratch memory_context.scratch_arena
#endif



/*
 *  Unsigned decimal into `memory`. Writes "0" for val == 0. NUL-terminated.
 */
static inline String_View uint_str(char* memory, u64 val)
{
    u64 digit_count = 0;

    if (val == 0)
    {
        memory[0] = '0';
        memory[1] = '\0';
        return string_view_from_cstr(memory);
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

/*
 *  Signed decimal into `memory` (leading '-' for negatives). NUL-terminated.
 */
static inline String_View int_str(char* memory, i64 val)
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

/*
 *  Fixed-point f64 with exactly 6 fractional digits (rounded).
 *  Whole part cast via (u64); tiny negative FP fraction clamped to 0.
 *  No NaN/Inf policy. Writes into `memory`; NUL-terminated.
 */
static inline String_View float_str(char* memory, f64 val)
{
    u64 index = 0;
    if (val < 0.0)
    {
        memory[index++] = '-';
        val = -val;
    }

    u64 whole = (u64)val;
    f64 fraction = val - (f64)whole;
    // FP error can make fraction slightly negative (e.g. 1.0 - 1.0).
    if (fraction < 0.0)
    {
        fraction = 0.0;
    }

    // Fixed 6 decimal places with rounding.
    u64 decimal = (u64)(fraction * 1000000.0 + 0.5);
    if (decimal >= 1000000)
    {
        whole++;
        decimal = 0;
    }

    String_View pre = uint_str(memory + index, whole);
    index += pre.length;
    memory[index++] = '.';

    // Write exactly 6 fractional digits (zero-padded).
    char digits[6];
    u64 d = decimal;
    for (i64 i = 5; i >= 0; i--)
    {
        digits[i] = (char)('0' + (d % 10));
        d /= 10;
    }
    for (u64 i = 0; i < 6; i++)
    {
        memory[index++] = digits[i];
    }
    memory[index] = '\0';

    return (String_View){
        .chars = memory,
        .length = index
    };
}

/*
 *  Hex as "0x" + 16 zero-padded uppercase digits into `memory` (19 bytes incl NUL).
 *  Used by mint_log %p / %h.
 */
static inline String_View hex_str(char* memory, u64 hex)
{
    const char digits[] = {
        '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'
    };

    memory[0] = '0';
    memory[1] = 'x';
    for (u64 i = 0; i < 16; i++)
    {
        memory[2 + i] = '0';
    }
    memory[18] = '\0';

    if (hex == 0)
    {
        return string_view_from_cstr(memory);
    }

    u64 index = 17;
    while (hex > 0 && index >= 2)
    {
        memory[index--] = digits[hex & 0xF];
        hex >>= 4;
    }
    return string_view_from_cstr(memory);
}

/*
 *  Static label for a log channel, e.g. "[ENGINE]". Unknown → "[UNKNOWN]".
 */
static inline String_View log_channel_to_str(Mint_Log_Channel channel)
{
    switch (channel)
    {
        case MINT_LOG_ENGINE:
            return string_view_from_cstr("[ENGINE]");
        case MINT_LOG_GRAPHICS:
            return string_view_from_cstr("[GRAPHICS]");
        case MINT_LOG_DATASTRUCTURE:
            return string_view_from_cstr("[DATA-STRUCTURE]");
        case MINT_LOG_MEMORY:
            return string_view_from_cstr("[MEMORY]");
        case MINT_LOG_FILE_CENTER:
            return string_view_from_cstr("[FILE-CENTER]");
        case MINT_LOG_INPUT:
            return string_view_from_cstr("[INPUT]");
        case MINT_LOG_ECS:
            return string_view_from_cstr("[ECS]");
        case MINT_LOG_WINDOW:
            return string_view_from_cstr("[WINDOW]");
        default:
            return string_view_from_cstr("[UNKNOWN]");
    }
}

/*
 *  Static label for a log level, e.g. "[INFO]". Unknown → "[UNKNOWN]".
 */
static inline String_View log_level_to_str(Mint_Log_Level level)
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
            return string_view_from_cstr("[ERROR]");
        default:
            return string_view_from_cstr("[UNKNOWN]");
    }
}

/*
 *  Format Mint_Date_Time as "[YYYY-MM-DD HH.MM.SS]" into `memory`.
 *  Zero-pads month/day/hour/minute/second. Expects wall-clock fields.
 */
static inline String_View date_str(char* memory, Mint_Date_Time date)
{
    char* start = memory;
    *memory++ = '[';

    String_View sv = uint_str(memory, (u64)date.year);
    memory += sv.length;
    *memory++ = '-';

    if (date.month < 10)
    {
        *memory++ = '0';
    }
    sv = uint_str(memory, (u64)date.month);
    memory += sv.length;
    *memory++ = '-';

    if (date.day < 10)
    {
        *memory++ = '0';
    }
    sv = uint_str(memory, (u64)date.day);
    memory += sv.length;
    *memory++ = ' ';

    if (date.hour < 10)
    {
        *memory++ = '0';
    }
    sv = uint_str(memory, (u64)date.hour);
    memory += sv.length;
    *memory++ = '.';

    if (date.minute < 10)
    {
        *memory++ = '0';
    }
    sv = uint_str(memory, (u64)date.minute);
    memory += sv.length;
    *memory++ = '.';

    if (date.second < 10)
    {
        *memory++ = '0';
    }
    sv = uint_str(memory, (u64)date.second);
    memory += sv.length;
    *memory++ = ']';
    *memory = '\0';

    return (String_View){
        .chars = start,
        .length = (u64)(memory - start)
    };
}

static inline String_View vec2_str(char* memory, Vec2 v)
{
    char* ptr = memory;

    *ptr++ = '(';

    String_View x = float_str(ptr, v.x);
    ptr += x.length;

    *ptr++ = ',';
    *ptr++ = ' ';

    String_View y = float_str(ptr, v.y);
    ptr += y.length;

    *ptr++ = ')';
    *ptr = '\0';

    return (String_View){
        .chars= memory,
        .length = (u64)(ptr - memory)
    };
}

static inline String_View vec3_str(char* memory, Vec3 v)
{
    char* ptr = memory;

    *ptr++ = '(';

    String_View x = float_str(ptr, v.x);
    ptr += x.length;

    *ptr++ = ',';
    *ptr++ = ' ';

    String_View y = float_str(ptr, v.y);
    ptr += y.length;

    *ptr++ = ',';
    *ptr++ = ' ';

    String_View z = float_str(ptr, v.z);

    ptr += z.length;

    *ptr++ = ')';
    *ptr = '\0';

    return (String_View){
        .chars= memory,
        .length = (u64)(ptr - memory)
    };
}

static inline String_View rect_str(char* memory, Rectangle_Geometry r)
{
    char* ptr = memory;

    memcpy(ptr, "Rect: pos ", 10);
    ptr += 10;

    String_View sv = vec2_str(ptr, r.pos);
    ptr += sv.length;

    memcpy(ptr, " size ", 6);
    ptr += 6;

    sv = vec2_str(ptr, r.size);
    ptr += sv.length;

    *ptr = '\0';

    return (String_View){
        .chars = memory,
        .length = (u64)(ptr - memory)
    };
}

static inline String_View circle_str(char* memory, Circle_Geometry c)
{
    char* ptr = memory;

    memcpy(ptr, "Circle: center ", 15);
    ptr += 15;

    String_View sv = vec2_str(ptr, c.center);
    ptr += sv.length;

    memcpy(ptr, " radius ", 8);
    ptr += 8;

    sv = float_str(ptr, c.radius);
    ptr += sv.length;

    *ptr = '\0';

    return (String_View){
        .chars = memory,
        .length = (u64)(ptr - memory)
    };
}

static inline String_View mint_component_to_str(Mint_Components component)
{
    switch (component)
    {
#define X(name) \
        case Mint_##name: \
            return string_view_from_cstr(#name);

        MINT_COMPONENT_LIST

#undef X
        default:
            return string_view_from_cstr("UNKNOWN");
    }
}

