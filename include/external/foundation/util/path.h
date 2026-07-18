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
 *
 *  Requires memory_context.persistent_heap for owned strings / split arrays.
 */

/*
 *  Heuristic asset kind from file extension (see path_guess_kind).
 */
typedef enum
{
    PATH_KIND_UNKNOWN = 0,
    PATH_KIND_IMAGE,
    PATH_KIND_CONFIG,
    PATH_KIND_SHADER,
    PATH_KIND_MESH,
} Path_Kind;

/*
 *  Segment callback for path_foreach_segment.
 *  Return true to continue; false to stop.
 */
typedef b8 (*Path_Segment_Fn)(String_View segment, void* user);

/*
 *  View over a C string (NULL → empty view). Does not allocate.
 */
String_View path_from_cstr(const char* path);

/*
 *  View over an owned String (NULL path → empty view).
 */
String_View path_view(const String* path);

/*
 *  Clone a view into a freelist-owned String. Caller string_destroy's.
 */
String path_to_string(String_View path);

/*
 *  True if chars is NULL or length is 0.
 */
b8 path_is_empty(String_View path);

/*
 *  True for '/', UNC '//…', or drive-absolute 'X:/' / 'X:\'.
 */
b8 path_is_absolute(String_View path);

/*
 *  Negation of path_is_absolute (empty counts as relative).
 */
b8 path_is_relative(String_View path);

/*
 *  True when path is exactly ".".
 */
b8 path_is_dot(String_View path);

/*
 *  True when path is exactly "..".
 */
b8 path_is_dotdot(String_View path);

/*
 *  True when path_extension(path) is non-empty.
 */
b8 path_has_extension(String_View path);

/*
 *  Parent directory view (static "." or "/" when appropriate). Into input or static.
 */
String_View path_dirname(String_View path);

/*
 *  Final path component (no trailing seps). Empty for root-only paths.
 */
String_View path_filename(String_View path);

/*
 *  Filename without the last extension (leading-dot names keep full name).
 */
String_View path_stem(String_View path);

/*
 *  Last extension without the dot (empty if none).
 */
String_View path_extension(String_View path);

/*
 *  Full multi-dot suffix after the first non-leading '.' (e.g. "tar.gz").
 */
String_View path_extensions(String_View path);

/*
 *  Join a + b with a single '/' when needed. Owned String; caller destroys.
 */
String path_join(String_View a, String_View b);

/*
 *  Left-fold path_join over parts. NULL or count==0 → owned ".".
 */
String path_join_n(const String_View* parts, u64 count);

/*
 *  path_join of two C strings (via path_from_cstr).
 */
String path_join_cstr(const char* a, const char* b);

/*
 *  Append component onto an owned, non-interned String in place.
 *  No-op if path is NULL or interned.
 */
void path_append(String* path, String_View component);

/*
 *  Replace/set the final extension (ext without requiring a leading dot).
 */
String path_with_extension(String_View path, const char* ext);

/*
 *  dirname(path) joined with filename.
 */
String path_with_filename(String_View path, String_View filename);

/*
 *  Same as path_with_extension (change last extension).
 */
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

/*
 *  True when normalize(a) equals normalize(b). Allocates temporaries.
 */
b8 path_equals(String_View a, String_View b);

/*
 *  Case-insensitive ASCII compare of path_extension vs ext (leading '.' ok).
 *  ext == NULL means "has no extension".
 */
b8 path_extension_equals(String_View path, const char* ext);

/*
 *  True if extension matches any entry in exts[0..count). False if exts is NULL.
 */
b8 path_match_extension(String_View path, const char* const* exts, u64 count);

/*
 *  True when child is parent or a descendant (lexical, after normalize).
 */
b8 path_is_under(String_View parent, String_View child);

/*
 *  Normalize then intern — stable String_View* for file-center map keys.
 *  Case is preserved.
 */
String_View* path_intern_key(String_View path);

/*
 *  Hashmap helpers: key is String_View* (same contract as hash_string_view).
 */
u64 hash_path(void* key);
b8 path_view_equals(void* key1, void* key2);

/* --- split / iterate ----------------------------------------------------- */

/*
 *  Array_Value of String_View segments (no empty segments).
 *  Views point into `path`; destroy the Array when done, not the views.
 */
Array* path_split(String_View path);

/*
 *  Call fn for each non-empty segment until fn returns false.
 */
void path_foreach_segment(String_View path, Path_Segment_Fn fn, void* user);

/* --- parser hints -------------------------------------------------------- */

/*
 *  Classify by extension (image/config/shader/mesh) or PATH_KIND_UNKNOWN.
 *  Extension match is case-insensitive ASCII.
 */
Path_Kind path_guess_kind(String_View path);
