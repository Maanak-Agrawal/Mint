#pragma once
#include"core/types.h"
#include"data_structures/array.h"

/*
 *  Mutable heap string. Owns chars on memory_context.persistent_heap unless interned.
 *  Mutators and destroy no-op when interned == true.
 */
typedef struct
{
    char* chars;
    u64 length;
    u64 capacity;
    b8 interned;
} String;

/*
 *  Non-owning string slice. Does not free chars.
 */
typedef struct
{
    const char* chars;
    u64 length;
} String_View;

/*
 *  Allocates a mutable copy of str (NUL-terminated). Empty/NULL → zeroed String.
 */
String string_create(const char* str);

/*
 *  Allocates a mutable String from a view (copies view.length bytes + NUL).
 */
String string_from_view(String_View view);

/*
 *  Non-owning view over a C string (strlen). NULL → zeroed view.
 */
String_View string_view_from_cstr(const char* str);

/*
 *  Non-owning view of string's current buffer.
 */
String_View string_view(String* string);

/*
 *  Frees chars unless interned or already empty; zeroes the String.
 */
void string_destroy(String* string);

/*
 *  Interns str in a process-wide pool. Returns a stable String_View* (immortal until process exit).
 *  No teardown API. Requires memory_context initialized.
 */
String_View* string_intern(const char* str);

/*
 *  Wraps an interned view as a String with interned = true (does not allocate or copy).
 *  Do not mutate or freelist-free chars.
 */
String string_from_interned_view(String_View* view);

/*
 *  Appends chars. No-op if interned.
 */
void string_concat(String* string, const char* chars);

/*
 *  Keeps [start, end) in place; end must be <= length and start <= end.
 */
void string_sub(String* string, const u64 start, const u64 end);

/*
 *  Strips leading/trailing whitespace (space, tab, newline, CR, VT, FF).
 */
void string_trim(String* string);

/*
 *  Replaces all non-overlapping occurrences of search with replacement. Empty search → no-op.
 */
void string_replace(String* string, const char* search, const char* replacement);

/*
 *  ASCII tolower / toupper in place. No-op if interned.
 */
void string_lower(String* string);
void string_upper(String* string);

/*
 *  First index of search, or (u64)-1 if not found.
 */
u64 string_indexof(String* string, const char* search);

b8 string_begins_with(String* string, const char* pattern);
b8 string_ends_with(String* string, const char* pattern);

/*
 *  Pads with repeating pattern until length == target_length. Empty pattern → no-op.
 */
void string_pad_start(String* string, const char* pattern, const u64 target_length);
void string_pad_end(String* string, const char* pattern, const u64 target_length);

/*
 *  Splits on delimeter into an Array of value-mode String.
 *  Caller must string_destroy each part, then array_destroy.
 *  NULL/empty delimiter → NULL (rejected).
 */
Array* string_split(String* string, const char* delimeter);

/*
 *  Joins an Array of String with seperator (NULL seperator → ""). Owns the returned String.
 */
String string_join(Array* chars, const char* seperator);

u64 string_view_indexof(String_View view, const char* search);
u64 string_view_indexof_view(String_View haystack, String_View needle);
b8 string_view_begins_with(String_View view, const char* pattern);
b8 string_view_ends_with(String_View view, const char* pattern);
b8 string_view_equals(String_View a, String_View b);

/*
 *  Same as string_split but over a view.
 */
Array* string_view_split(String_View view, const char* delimeter);

/*
 *  djb2-style hash for hashmap keys that are String_View* (not String_View by value).
 */
u64 hash_string_view(void* key);
