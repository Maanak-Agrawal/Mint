#pragma once
#include"core/types.h"
#include"data_structures/string.h"
#include"data_structures/array.h"

/*
 *  Pure path string helpers (no filesystem I/O).
 *
 *  Logical form uses '/' as the separator. '\' is accepted on input.
 *  Owned results are freelist Strings (null-terminated); destroy with string_destroy.
 *  Views returned by dirname/filename/stem/extension point into the input (or static ".").
 *
 *  Stem / extension policy: last '.' in the filename, except a leading '.' alone
 *  (e.g. ".gitignore") has no extension. path_extensions is the full multi-dot suffix.
 */

typedef enum
{
    PATH_KIND_UNKNOWN = 0,
    PATH_KIND_IMAGE,
    PATH_KIND_CONFIG,
    PATH_KIND_SHADER,
    PATH_KIND_MESH,
} Path_Kind;

/* Continue iterating when true; stop when false. */
typedef b8 (*Path_Segment_Fn)(String_View segment, void* user);

String_View path_from_cstr(const char* path);
String_View path_view(const String* path);
String path_to_string(String_View path);

b8 path_is_empty(String_View path);
b8 path_is_absolute(String_View path);
b8 path_is_relative(String_View path);
b8 path_is_dot(String_View path);
b8 path_is_dotdot(String_View path);
b8 path_has_extension(String_View path);

String_View path_dirname(String_View path);
String_View path_filename(String_View path);
String_View path_stem(String_View path);
String_View path_extension(String_View path);
String_View path_extensions(String_View path);

String path_join(String_View a, String_View b);
String path_join_n(const String_View* parts, u64 count);
String path_join_cstr(const char* a, const char* b);
void path_append(String* path, String_View component);

String path_with_extension(String_View path, const char* ext);
String path_with_filename(String_View path, String_View filename);
String path_change_extension(String_View path, const char* ext);

/*
 *  Collapse '.', '..', redundant separators; unify to '/'.
 *  Empty input becomes ".". Trailing '/' dropped except for root "/".
 *  Preserves a Windows drive prefix (e.g. "C:") when present.
 */
String path_normalize(String_View path);

/*
 *  Join root + rel then normalize. If rel is absolute, normalize(rel) only.
 */
String path_resolve(String_View root, String_View rel);

/*
 *  Lexical relative path from `from` to `to` (no filesystem).
 *  Both sides are normalized first. Returns "." when equal.
 */
String path_lexically_relative(String_View from, String_View to);

/* --- equality / hash / cache keys ---------------------------------------- */

b8 path_equals(String_View a, String_View b);
b8 path_extension_equals(String_View path, const char* ext);
b8 path_match_extension(String_View path, const char* const* exts, u64 count);

/* True when child is parent or a descendant (lexical, after normalize). */
b8 path_is_under(String_View parent, String_View child);

/*
 *  Normalize then intern — stable String_View* for file-center map keys.
 *  Case is preserved.
 */
String_View* path_intern_key(String_View path);

/* Hashmap helpers: key is String_View* (same contract as hash_string_view). */
u64 hash_path(void* key);
b8 path_view_equals(void* key1, void* key2);

/* --- split / iterate ----------------------------------------------------- */

/*
 *  Array_Value of String_View segments (no empty segments).
 *  Views point into `path`; destroy the Array when done, not the views.
 */
Array* path_split(String_View path);

void path_foreach_segment(String_View path, Path_Segment_Fn fn, void* user);

/* --- parser hints -------------------------------------------------------- */

Path_Kind path_guess_kind(String_View path);
