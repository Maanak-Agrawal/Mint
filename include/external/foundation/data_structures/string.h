#pragma once
#include"core/types.h"
#include"data_structures/array.h"

typedef struct
{
    char* chars;
    u64 length;
    u64 capacity;
    b8 interned;
} String;

typedef struct
{
    const char* chars;
    u64 length;
} String_View;

String string_create(const char* str);
String string_from_view(String_View view);
String_View string_view_from_cstr(const char* str);
String_View string_view(String* string);
void string_destroy(String* string);

String_View* string_intern(const char* str);
String string_from_interned_view(String_View* view);

void string_concat(String* string, const char* chars);
void string_sub(String* string, const u64 start, const u64 end);
void string_trim(String* string);
void string_replace(String* string, const char* search, const char* replacement);
void string_lower(String* string);
void string_upper(String* string);
u64 string_indexof(String* string, const char* search);
b8 string_begins_with(String* string, const char* pattern);
b8 string_ends_with(String* string, const char* pattern);
void string_pad_start(String* string, const char* pattern, const u64 target_length);
void string_pad_end(String* string, const char* pattern, const u64 target_length);
Array* string_split(String* string, const char* delimeter);
String string_join(Array* chars, const char* seperator);

u64 string_view_indexof(String_View view, const char* search);
u64 string_view_indexof_view(String_View haystack, String_View needle);
b8 string_view_begins_with(String_View view, const char* pattern);
b8 string_view_ends_with(String_View view, const char* pattern);
b8 string_view_equals(String_View a, String_View b);
Array* string_view_split(String_View view, const char* delimeter);

u64 hash_string_view(void* key);

