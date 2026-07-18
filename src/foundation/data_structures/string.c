#include"data_structures/string.h"
#include"data_structures/hashmap.h"
#include"allocators/arena.h"
#include"allocators/freelist.h"
#include"core/hash.h"
#include"core/logger.h"
#include"core/memory_context.h"
#include"platform/virtual_memory.h"
#include<string.h>
#include<ctype.h>

#define STRING_BASE_CAPACITY 16
#define STRING_NOT_FOUND ((u64)-1)

static b8 string_cstr_equals(void* key1, void* key2)
{
    return strcmp((const char*)key1, (const char*)key2) == 0;
}

static b8 string_is_whitespace(const char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

static Hashmap g_string_intern_map;
static Arena* g_string_intern_arena;
static b8 g_string_intern_ready;

static void string_intern_ensure(void)
{
    if (g_string_intern_ready)
    {
        return;
    }

    g_string_intern_arena = arena_create(MB(16), vm_page_size());
    g_string_intern_map = hashmap_create(
        memory_context.persistent_heap,
        Hashmap_Referenced,
        sizeof(char*),
        alignof(char*),
        sizeof(String_View*),
        alignof(String_View*),
        hashcstr,
        string_cstr_equals
    );
    g_string_intern_ready = true;
}

static b8 string_ensure_capacity(String* string, const u64 min_capacity)
{
    if (string == NULL || string->interned)
    {
        return false;
    }

    if (string->capacity >= min_capacity)
    {
        return true;
    }

    u64 new_capacity = string->capacity ? string->capacity : STRING_BASE_CAPACITY;
    while (new_capacity < min_capacity)
    {
        new_capacity *= 2;
    }

    u64 old_bytes = string->capacity + 1;
    u64 new_bytes = new_capacity + 1;
    char* new_chars = (char*)freelist_realloc(
        memory_context.persistent_heap,
        (u8*)string->chars,
        old_bytes,
        new_bytes,
        alignof(char),
        MINT_ALLOCATION_NONE
    );

    if (new_chars == NULL)
    {
        DATASTRUCTURE_ERROR("string_ensure_capacity failed for string %p (need %u)", string, min_capacity);
        return false;
    }

    string->chars = new_chars;
    string->capacity = new_capacity;
    return true;
}

static b8 string_view_pattern_len(const char* pattern, u64* out_len)
{
    if (pattern == NULL)
    {
        return false;
    }

    *out_len = strlen(pattern);
    return *out_len > 0;
}

String string_create(const char* str)
{
    String string = {0};

    if (str == NULL)
    {
        return string;
    }

    u64 length = strlen(str);
    string.length = length;
    string.capacity = length > 0 ? length : STRING_BASE_CAPACITY;
    string.chars = (char*)freelist_alloc(
        memory_context.persistent_heap,
        string.capacity + 1,
        alignof(char),
        MINT_ALLOCATION_NONE
    );

    if (string.chars == NULL)
    {
        DATASTRUCTURE_ERROR("create_string failed to allocate %u bytes", string.capacity + 1);
        return (String){0};
    }

    memcpy(string.chars, str, length + 1);
    return string;
}

String string_from_view(String_View view)
{
    String string = {0};

    if (view.chars == NULL)
    {
        return string;
    }

    string.length = view.length;
    string.capacity = view.length > 0 ? view.length : STRING_BASE_CAPACITY;
    string.chars = (char*)freelist_alloc(
        memory_context.persistent_heap,
        string.capacity + 1,
        alignof(char),
        MINT_ALLOCATION_NONE
    );

    if (string.chars == NULL)
    {
        DATASTRUCTURE_ERROR("string_from_view failed to allocate %u bytes", string.capacity + 1);
        return (String){0};
    }

    if (view.length > 0)
    {
        memcpy(string.chars, view.chars, view.length);
    }
    string.chars[view.length] = '\0';
    return string;
}

String_View string_view_from_cstr(const char* str)
{
    if (str == NULL)
    {
        return (String_View){0};
    }

    return (String_View){ .chars = str, .length = strlen(str) };
}

String_View string_view(String* string)
{
    if (string == NULL || string->chars == NULL)
    {
        return (String_View){0};
    }

    return (String_View){ .chars = string->chars, .length = string->length };
}

void string_destroy(String* string)
{
    if (string == NULL || string->chars == NULL || string->interned)
    {
        return;
    }

    freelist_free(memory_context.persistent_heap, (u8*)string->chars);
    *string = (String){0};
}

String_View* string_intern(const char* str)
{
    if (str == NULL)
    {
        return NULL;
    }

    string_intern_ensure();

    String_View* existing = (String_View*)hashmap_get(&g_string_intern_map, (void*)str);
    if (existing != NULL)
    {
        return existing;
    }

    u64 length = strlen(str);
    char* stored = (char*)arena_alloc(g_string_intern_arena, length + 1, alignof(char), MINT_ALLOCATION_NONE);
    if (stored == NULL)
    {
        DATASTRUCTURE_ERROR("string_intern failed to allocate interned copy");
        return NULL;
    }

    memcpy(stored, str, length + 1);

    String_View* view = flallocate(memory_context.persistent_heap, String_View, MINT_ALLOCATION_NONE);
    if (view == NULL)
    {
        DATASTRUCTURE_ERROR("string_intern failed to allocate String_View wrapper");
        return NULL;
    }

    *view = (String_View){ .chars = stored, .length = length };
    hashmap_put(&g_string_intern_map, stored, view, NULL);
    return view;
}

String string_from_interned_view(String_View* view)
{
    if (view == NULL || view->chars == NULL)
    {
        return (String){0};
    }

    return (String){
        .chars = (char*)view->chars,
        .length = view->length,
        .capacity = view->length,
        .interned = true,
    };
}

void string_concat(String* string, const char* chars)
{
    if (string == NULL || string->interned || chars == NULL)
    {
        return;
    }

    u64 append_len = strlen(chars);
    u64 new_length = string->length + append_len;

    if (!string_ensure_capacity(string, new_length))
    {
        return;
    }

    memcpy(string->chars + string->length, chars, append_len + 1);
    string->length = new_length;
}

void string_sub(String* string, const u64 start, const u64 end)
{
    if (string == NULL || string->interned || string->chars == NULL)
    {
        return;
    }

    if (start > end || end > string->length)
    {
        return;
    }

    u64 new_length = end - start;
    if (new_length > 0)
    {
        memmove(string->chars, string->chars + start, new_length);
    }
    string->chars[new_length] = '\0';
    string->length = new_length;
}

void string_trim(String* string)
{
    if (string == NULL || string->interned || string->chars == NULL || string->length == 0)
    {
        return;
    }

    u64 start = 0;
    while (start < string->length && string_is_whitespace(string->chars[start]))
    {
        start++;
    }

    u64 end = string->length;
    while (end > start && string_is_whitespace(string->chars[end - 1]))
    {
        end--;
    }

    string_sub(string, start, end);
}

void string_replace(String* string, const char* search, const char* replacement)
{
    if (string == NULL || string->interned || search == NULL || replacement == NULL)
    {
        return;
    }

    u64 search_len = strlen(search);
    if (search_len == 0)
    {
        return;
    }

    u64 replacement_len = strlen(replacement);
    u64 scan = 0;

    while (scan + search_len <= string->length)
    {
        if (memcmp(string->chars + scan, search, search_len) != 0)
        {
            scan++;
            continue;
        }

        u64 tail_len = string->length - (scan + search_len);
        u64 new_length = string->length - search_len + replacement_len;

        if (!string_ensure_capacity(string, new_length))
        {
            return;
        }

        if (replacement_len != search_len)
        {
            memmove(
                string->chars + scan + replacement_len,
                string->chars + scan + search_len,
                tail_len + 1
            );
        }

        if (replacement_len > 0)
        {
            memcpy(string->chars + scan, replacement, replacement_len);
        }

        string->length = new_length;
        scan += replacement_len > 0 ? replacement_len : 1;
    }

    string->chars[string->length] = '\0';
}

void string_lower(String* string)
{
    if (string == NULL || string->interned || string->chars == NULL)
    {
        return;
    }

    for (u64 i = 0; i < string->length; i++)
    {
        string->chars[i] = (char)tolower((unsigned char)string->chars[i]);
    }
}

void string_upper(String* string)
{
    if (string == NULL || string->interned || string->chars == NULL)
    {
        return;
    }

    for (u64 i = 0; i < string->length; i++)
    {
        string->chars[i] = (char)toupper((unsigned char)string->chars[i]);
    }
}

u64 string_view_indexof_view(String_View haystack, String_View needle)
{
    if (haystack.chars == NULL || needle.chars == NULL || needle.length == 0)
    {
        return STRING_NOT_FOUND;
    }

    if (needle.length > haystack.length)
    {
        return STRING_NOT_FOUND;
    }

    for (u64 i = 0; i + needle.length <= haystack.length; i++)
    {
        if (memcmp(haystack.chars + i, needle.chars, needle.length) == 0)
        {
            return i;
        }
    }

    return STRING_NOT_FOUND;
}

u64 string_view_indexof(String_View view, const char* search)
{
    u64 search_len = 0;
    if (!string_view_pattern_len(search, &search_len))
    {
        return STRING_NOT_FOUND;
    }

    return string_view_indexof_view(view, (String_View){ .chars = search, .length = search_len });
}

u64 string_indexof(String* string, const char* search)
{
    if (string == NULL)
    {
        return STRING_NOT_FOUND;
    }

    return string_view_indexof(string_view(string), search);
}

b8 string_view_begins_with(String_View view, const char* pattern)
{
    u64 pattern_len = 0;
    if (!string_view_pattern_len(pattern, &pattern_len) || pattern_len > view.length)
    {
        return false;
    }

    return memcmp(view.chars, pattern, pattern_len) == 0;
}

b8 string_view_ends_with(String_View view, const char* pattern)
{
    u64 pattern_len = 0;
    if (!string_view_pattern_len(pattern, &pattern_len) || pattern_len > view.length)
    {
        return false;
    }

    return memcmp(view.chars + view.length - pattern_len, pattern, pattern_len) == 0;
}

b8 string_view_equals(String_View a, String_View b)
{
    if (a.length != b.length)
    {
        return false;
    }

    if (a.length == 0)
    {
        return true;
    }

    return memcmp(a.chars, b.chars, a.length) == 0;
}

b8 string_begins_with(String* string, const char* pattern)
{
    if (string == NULL)
    {
        return false;
    }

    return string_view_begins_with(string_view(string), pattern);
}

b8 string_ends_with(String* string, const char* pattern)
{
    if (string == NULL)
    {
        return false;
    }

    return string_view_ends_with(string_view(string), pattern);
}

static void string_pad(String* string, const char* pattern, const u64 target_length, const b8 pad_start)
{
    if (string == NULL || string->interned || pattern == NULL)
    {
        return;
    }

    u64 pattern_len = strlen(pattern);
    if (pattern_len == 0 || string->length >= target_length)
    {
        return;
    }

    u64 pad_total = target_length - string->length;
    if (!string_ensure_capacity(string, target_length))
    {
        return;
    }

    if (pad_start)
    {
        memmove(string->chars + pad_total, string->chars, string->length + 1);
        for (u64 i = 0; i < pad_total; i++)
        {
            string->chars[i] = pattern[i % pattern_len];
        }
    }
    else
    {
        for (u64 i = 0; i < pad_total; i++)
        {
            string->chars[string->length + i] = pattern[i % pattern_len];
        }
        string->chars[target_length] = '\0';
    }

    string->length = target_length;
}

void string_pad_start(String* string, const char* pattern, const u64 target_length)
{
    string_pad(string, pattern, target_length, true);
}

void string_pad_end(String* string, const char* pattern, const u64 target_length)
{
    string_pad(string, pattern, target_length, false);
}

static Array* string_view_split_internal(String_View view, const char* delimeter)
{
    u64 delim_len = 0;
    if (!string_view_pattern_len(delimeter, &delim_len))
    {
        return NULL;
    }

    Array* parts = arr_create(String, Array_Value);
    if (parts == NULL)
    {
        return NULL;
    }

    if (view.chars == NULL || view.length == 0)
    {
        String empty = string_create("");
        array_push(parts, &empty);
        return parts;
    }

    u64 start = 0;
    for (u64 i = 0; i + delim_len <= view.length; i++)
    {
        if (memcmp(view.chars + i, delimeter, delim_len) == 0)
        {
            String_View segment = { .chars = view.chars + start, .length = i - start };
            String part = string_from_view(segment);
            array_push(parts, &part);
            i += delim_len - 1;
            start = i + 1;
        }
    }

    String_View tail = { .chars = view.chars + start, .length = view.length - start };
    String part = string_from_view(tail);
    array_push(parts, &part);
    return parts;
}

Array* string_split(String* string, const char* delimeter)
{
    if (string == NULL)
    {
        return NULL;
    }

    return string_view_split(string_view(string), delimeter);
}

Array* string_view_split(String_View view, const char* delimeter)
{
    return string_view_split_internal(view, delimeter);
}

String string_join(Array* chars, const char* seperator)
{
    String result = {0};

    if (chars == NULL)
    {
        return result;
    }

    const char* sep = seperator != NULL ? seperator : "";

    for (u64 i = 0; i < chars->length; i++)
    {
        String* part = (String*)array_get(chars, i);
        if (part == NULL)
        {
            continue;
        }

        if (i > 0)
        {
            string_concat(&result, sep);
        }

        if (part->chars != NULL)
        {
            if (result.chars == NULL)
            {
                result = string_from_view(string_view(part));
            }
            else
            {
                string_concat(&result, part->chars);
            }
        }
    }

    if (result.chars == NULL)
    {
        result = string_create("");
    }

    return result;
}

u64 hash_string_view(void* key)
{
    String_View* view = ((String_View*)(key));
    u64 hash = 5381;
    for (u64 i = 0; i < view->length; i++)
    {
        hash = ((hash << 5) + hash) + (u8)view->chars[i]; // hash * 33 + c
    }

    return hash;
}

