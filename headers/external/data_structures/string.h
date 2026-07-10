#pragma once
#include"core/types.h"
#include"data_structures/array.h"

typedef struct
{
    char* chars;
    u64 length;
    u64 capacity;
    // not used currently
    b8 interned;
} String;

typedef struct
{
    const char* chars;
    u64 length;
} String_View;

String create_string(const char* str);
String string_intern(const char* str); // if this is implemented, strcmp() is useless and we should have a dedicated string heap/arena
void string_concat(String* string, const char* chars);
void string_sub(String* string, const u64 start, const u64 end);
void string_trim(String* string);
void string_replace(String* string);
void string_lower(String* string);
void string_upper(String* string);
u64 string_indexof(String* string, const char* search);
b8 string_begins_with(String* string, const char* pattern);
b8 string_ends_with(String* string, const char* pattern);
void string_pad_start(String* string, const char* pattern, const u64 target_length);
void string_pad_end(String* string, const char* pattern, const u64 target_length);
Array* string_split(String* string, const char* delimeter);
String string_join(Array* chars, const char* seperator);

String_View string_view(String* string);

