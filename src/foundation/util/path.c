#include"util/path.h"
#include"core/logger.h"
#include"core/memory_context.h"
#include"allocators/freelist.h"
#include<string.h>

static const char PATH_DOT_CHARS[] = ".";
static const char PATH_DOTDOT_CHARS[] = "..";
static const char PATH_ROOT_CHARS[] = "/";

static String_View path_empty_view()
{
    return (String_View){0};
}

static String_View path_dot_view()
{
    return (String_View){ .chars = PATH_DOT_CHARS, .length = 1 };
}

static String_View path_dotdot_view()
{
    return (String_View){ .chars = PATH_DOTDOT_CHARS, .length = 2 };
}

static String_View path_root_view()
{
    return (String_View){ .chars = PATH_ROOT_CHARS, .length = 1 };
}

static b8 path_is_sep(char c)
{
    return c == '/' || c == '\\';
}

static String_View path_slice(String_View path, u64 start, u64 end)
{
    if (path.chars == NULL || start > end || end > path.length)
    {
        return path_empty_view();
    }

    return (String_View){
        .chars = path.chars + start,
        .length = end - start
    };
}

static char path_ascii_lower(char c)
{
    if (c >= 'A' && c <= 'Z')
    {
        return (char)(c - 'A' + 'a');
    }
    return c;
}

static b8 path_ascii_iequals(String_View a, const char* b)
{
    if (b == NULL)
    {
        return a.length == 0;
    }

    u64 i = 0;
    for (; i < a.length && b[i] != '\0'; i++)
    {
        if (path_ascii_lower(a.chars[i]) != path_ascii_lower(b[i]))
        {
            return false;
        }
    }

    return i == a.length && b[i] == '\0';
}

/*
 *  Absolute forms:
 *    /foo
 *    C:/foo  or  C:\foo
 *    //server/share  (UNC, after normalizing seps)
 */
static u64 path_root_end(String_View path)
{
    if (path.chars == NULL || path.length == 0)
    {
        return 0;
    }

    if (path_is_sep(path.chars[0]))
    {
        /* UNC: //server/... — keep leading "//" as root marker length 2 when doubled */
        if (path.length > 1 && path_is_sep(path.chars[1]))
        {
            return 2;
        }
        return 1;
    }

    if (path.length >= 2
        && ((path.chars[0] >= 'A' && path.chars[0] <= 'Z')
            || (path.chars[0] >= 'a' && path.chars[0] <= 'z'))
        && path.chars[1] == ':')
    {
        if (path.length >= 3 && path_is_sep(path.chars[2]))
        {
            return 3; /* C:/ */
        }
        return 2; /* C:  (drive-relative; not treated as absolute by path_is_absolute) */
    }

    return 0;
}

static u64 path_trim_trailing_seps(String_View path)
{
    u64 end = path.length;
    while (end > 0 && path_is_sep(path.chars[end - 1]))
    {
        end--;
    }
    return end;
}

static b8 path_string_append_view(String* out, String_View view)
{
    if (out == NULL || out->interned)
    {
        return false;
    }

    if (view.chars == NULL || view.length == 0)
    {
        return true;
    }

    u64 new_length = out->length + view.length;
    u64 need_cap = new_length;
    if (out->capacity < need_cap)
    {
        u64 new_cap = out->capacity ? out->capacity : 16;
        while (new_cap < need_cap)
        {
            new_cap *= 2;
        }

        char* grown = (char*)freelist_realloc(
            memory_context.persistent_heap,
            (u8*)out->chars,
            out->capacity ? out->capacity + 1 : 0,
            new_cap + 1,
            alignof(char),
            MINT_ALLOCATION_NONE
        );
        if (grown == NULL)
        {
            ENGINE_ERROR("path: allocation failed while appending");
            return false;
        }
        out->chars = grown;
        out->capacity = new_cap;
    }

    memcpy(out->chars + out->length, view.chars, view.length);
    out->length = new_length;
    out->chars[out->length] = '\0';
    return true;
}

static b8 path_string_append_char(String* out, char c)
{
    return path_string_append_view(out, (String_View){ .chars = &c, .length = 1 });
}

static String path_string_create_empty(u64 hint_capacity)
{
    String string = {0};
    u64 cap = hint_capacity > 0 ? hint_capacity : 16;
    string.chars = (char*)freelist_alloc(
        memory_context.persistent_heap,
        cap + 1,
        alignof(char),
        MINT_ALLOCATION_NONE
    );
    if (string.chars == NULL)
    {
        ENGINE_ERROR("path: failed to allocate string");
        return (String){0};
    }
    string.chars[0] = '\0';
    string.capacity = cap;
    string.length = 0;
    return string;
}

static String path_clone_view(String_View view)
{
    if (view.chars == NULL)
    {
        return path_string_create_empty(0);
    }
    return string_from_view(view);
}

/* --- construction / views ------------------------------------------------ */

String_View path_from_cstr(const char* path)
{
    return string_view_from_cstr(path);
}

String_View path_view(const String* path)
{
    if (path == NULL)
    {
        return path_empty_view();
    }
    return string_view((String*)path);
}

String path_to_string(String_View path)
{
    return path_clone_view(path);
}

/* --- classification ------------------------------------------------------ */

b8 path_is_empty(String_View path)
{
    return path.chars == NULL || path.length == 0;
}

b8 path_is_absolute(String_View path)
{
    if (path_is_empty(path))
    {
        return false;
    }

    if (path_is_sep(path.chars[0]))
    {
        return true;
    }

    /* Drive absolute: C:/ or C:\ */
    if (path.length >= 3
        && ((path.chars[0] >= 'A' && path.chars[0] <= 'Z')
            || (path.chars[0] >= 'a' && path.chars[0] <= 'z'))
        && path.chars[1] == ':'
        && path_is_sep(path.chars[2]))
    {
        return true;
    }

    return false;
}

b8 path_is_relative(String_View path)
{
    return !path_is_absolute(path);
}

b8 path_is_dot(String_View path)
{
    return path.length == 1 && path.chars != NULL && path.chars[0] == '.';
}

b8 path_is_dotdot(String_View path)
{
    return path.length == 2
        && path.chars != NULL
        && path.chars[0] == '.'
        && path.chars[1] == '.';
}

b8 path_has_extension(String_View path)
{
    return path_extension(path).length > 0;
}

/* --- decomposition ------------------------------------------------------- */

String_View path_filename(String_View path)
{
    if (path_is_empty(path))
    {
        return path_empty_view();
    }

    u64 end = path_trim_trailing_seps(path);
    if (end == 0)
    {
        return path_empty_view();
    }

    u64 start = end;
    while (start > 0 && !path_is_sep(path.chars[start - 1]))
    {
        start--;
    }

    return path_slice(path, start, end);
}

String_View path_dirname(String_View path)
{
    if (path_is_empty(path))
    {
        return path_dot_view();
    }

    u64 end = path_trim_trailing_seps(path);
    if (end == 0)
    {
        /* All separators → root */
        return path_is_absolute(path) ? path_root_view() : path_dot_view();
    }

    u64 start = end;
    while (start > 0 && !path_is_sep(path.chars[start - 1]))
    {
        start--;
    }

    if (start == 0)
    {
        return path_dot_view();
    }

    /* Include drive root "C:/" as dirname of "C:/foo" */
    u64 root = path_root_end(path);
    u64 dir_end = start;
    while (dir_end > root && path_is_sep(path.chars[dir_end - 1]))
    {
        dir_end--;
    }

    if (dir_end == 0)
    {
        return path_is_absolute(path) ? path_root_view() : path_dot_view();
    }

    if (dir_end <= root && root > 0)
    {
        /* Stay at root: "/" or "C:/" */
        if (path_is_sep(path.chars[0]))
        {
            return path_root_view();
        }
        return path_slice(path, 0, root);
    }

    return path_slice(path, 0, dir_end);
}

static u64 path_stem_dot_index(String_View filename)
{
    if (filename.chars == NULL || filename.length == 0)
    {
        return (u64)-1;
    }

    u64 i = filename.length;
    while (i > 0)
    {
        i--;
        if (filename.chars[i] == '.')
        {
            /* Leading-dot-only name (".gitignore") has no extension. */
            if (i == 0)
            {
                return (u64)-1;
            }
            return i;
        }
    }

    return (u64)-1;
}

String_View path_stem(String_View path)
{
    String_View name = path_filename(path);
    u64 dot = path_stem_dot_index(name);
    if (dot == (u64)-1)
    {
        return name;
    }
    return path_slice(name, 0, dot);
}

String_View path_extension(String_View path)
{
    String_View name = path_filename(path);
    u64 dot = path_stem_dot_index(name);
    if (dot == (u64)-1 || dot + 1 >= name.length)
    {
        return path_empty_view();
    }
    return path_slice(name, dot + 1, name.length);
}

String_View path_extensions(String_View path)
{
    String_View name = path_filename(path);
    if (name.chars == NULL || name.length < 2)
    {
        return path_empty_view();
    }

    /* First '.' after a non-empty stem character (skip leading '.'). */
    u64 start = 0;
    if (name.chars[0] == '.')
    {
        start = 1;
    }

    for (u64 i = start; i < name.length; i++)
    {
        if (name.chars[i] == '.')
        {
            if (i + 1 >= name.length)
            {
                return path_empty_view();
            }
            return path_slice(name, i + 1, name.length);
        }
    }

    return path_empty_view();
}

/* --- composition --------------------------------------------------------- */

String path_join(String_View a, String_View b)
{
    if (path_is_empty(a))
    {
        return path_clone_view(b);
    }
    if (path_is_empty(b))
    {
        return path_clone_view(a);
    }
    if (path_is_absolute(b))
    {
        return path_clone_view(b);
    }

    b8 a_ends_sep = path_is_sep(a.chars[a.length - 1]);
    u64 need = a.length + b.length + (a_ends_sep ? 0 : 1);
    String out = path_string_create_empty(need);
    if (out.chars == NULL)
    {
        return (String){0};
    }

    if (!path_string_append_view(&out, a))
    {
        string_destroy(&out);
        return (String){0};
    }
    if (!a_ends_sep)
    {
        if (!path_string_append_char(&out, '/'))
        {
            string_destroy(&out);
            return (String){0};
        }
    }
    if (!path_string_append_view(&out, b))
    {
        string_destroy(&out);
        return (String){0};
    }

    return out;
}

String path_join_n(const String_View* parts, u64 count)
{
    if (parts == NULL || count == 0)
    {
        return path_clone_view(path_dot_view());
    }

    String acc = path_clone_view(parts[0]);
    for (u64 i = 1; i < count; i++)
    {
        String next = path_join(string_view(&acc), parts[i]);
        string_destroy(&acc);
        acc = next;
        if (acc.chars == NULL)
        {
            return (String){0};
        }
    }
    return acc;
}

String path_join_cstr(const char* a, const char* b)
{
    return path_join(path_from_cstr(a), path_from_cstr(b));
}

void path_append(String* path, String_View component)
{
    if (path == NULL || path->interned)
    {
        return;
    }

    if (path_is_empty(component))
    {
        return;
    }

    if (path_is_absolute(component))
    {
        string_destroy(path);
        *path = path_clone_view(component);
        return;
    }

    if (path->chars == NULL)
    {
        *path = path_clone_view(component);
        return;
    }

    if (path->length > 0 && !path_is_sep(path->chars[path->length - 1]))
    {
        path_string_append_char(path, '/');
    }
    path_string_append_view(path, component);
}

String path_with_filename(String_View path, String_View filename)
{
    String_View dir = path_dirname(path);
    if (path_is_dot(dir) && path_is_relative(path) && path_filename(path).length == path.length)
    {
        return path_clone_view(filename);
    }
    if (string_view_equals(dir, path_root_view()))
    {
        String out = path_string_create_empty(1 + filename.length);
        path_string_append_char(&out, '/');
        path_string_append_view(&out, filename);
        return out;
    }
    return path_join(dir, filename);
}

String path_with_extension(String_View path, const char* ext)
{
    String_View dir = path_dirname(path);
    String_View stem = path_stem(path);

    String name = path_string_create_empty(stem.length + (ext ? strlen(ext) : 0) + 1);
    if (name.chars == NULL)
    {
        return (String){0};
    }
    path_string_append_view(&name, stem);

    if (ext != NULL && ext[0] != '\0')
    {
        if (ext[0] != '.')
        {
            path_string_append_char(&name, '.');
        }
        path_string_append_view(&name, string_view_from_cstr(ext));
    }

    String result;
    if (path_is_dot(dir) && !path_is_absolute(path))
    {
        result = name;
    }
    else
    {
        result = path_join(dir, string_view(&name));
        string_destroy(&name);
    }
    return result;
}

String path_change_extension(String_View path, const char* ext)
{
    return path_with_extension(path, ext);
}

/* --- normalize / resolve ------------------------------------------------- */

static void path_push_segment(Array* stack, String_View seg, b8 absolute)
{
    if (path_is_dot(seg))
    {
        return;
    }

    if (path_is_dotdot(seg))
    {
        if (stack->length > 0)
        {
            String_View* top = (String_View*)array_back(stack);
            if (top != NULL && !path_is_dotdot(*top))
            {
                array_pop(stack, NULL);
                return;
            }
        }
        if (!absolute)
        {
            array_push(stack, &seg);
        }
        return;
    }

    array_push(stack, &seg);
}

String path_normalize(String_View path)
{
    if (path_is_empty(path))
    {
        return path_clone_view(path_dot_view());
    }

    b8 absolute = path_is_absolute(path);
    b8 unc = path.length >= 2 && path_is_sep(path.chars[0]) && path_is_sep(path.chars[1]);
    b8 drive_abs = absolute
        && path.length >= 3
        && path.chars[1] == ':'
        && path_is_sep(path.chars[2]);
    b8 drive_rel = !absolute
        && path.length >= 2
        && path.chars[1] == ':'
        && ((path.chars[0] >= 'A' && path.chars[0] <= 'Z')
            || (path.chars[0] >= 'a' && path.chars[0] <= 'z'));

    u64 body_start = 0;
    if (unc)
    {
        body_start = 2;
    }
    else if (absolute && path_is_sep(path.chars[0]))
    {
        body_start = 1;
    }
    else if (drive_abs)
    {
        body_start = 3;
    }
    else if (drive_rel)
    {
        body_start = 2;
    }

    Array* stack = arr_create(String_View, Array_Value);
    if (stack == NULL)
    {
        return (String){0};
    }

    /* UNC keeps server/share segments; '..' still cannot escape the root. */
    b8 anchored = absolute || unc;

    u64 i = body_start;
    while (i < path.length)
    {
        while (i < path.length && path_is_sep(path.chars[i]))
        {
            i++;
        }
        if (i >= path.length)
        {
            break;
        }

        u64 start = i;
        while (i < path.length && !path_is_sep(path.chars[i]))
        {
            i++;
        }

        String_View seg = path_slice(path, start, i);
        path_push_segment(stack, seg, anchored);
    }

    String out = path_string_create_empty(path.length > 0 ? path.length : 1);
    if (out.chars == NULL)
    {
        array_destroy(stack);
        return (String){0};
    }

    if (unc)
    {
        path_string_append_view(&out, (String_View){ .chars = "//", .length = 2 });
    }
    else if (absolute && path_is_sep(path.chars[0]))
    {
        path_string_append_char(&out, '/');
    }
    else if (drive_abs || drive_rel)
    {
        path_string_append_char(&out, path.chars[0]);
        path_string_append_char(&out, ':');
        if (drive_abs)
        {
            path_string_append_char(&out, '/');
        }
    }

    for (u64 s = 0; s < stack->length; s++)
    {
        String_View* seg = (String_View*)array_get(stack, s);
        if (seg == NULL)
        {
            continue;
        }
        if (out.length > 0 && !path_is_sep(out.chars[out.length - 1]))
        {
            path_string_append_char(&out, '/');
        }
        path_string_append_view(&out, *seg);
    }

    array_destroy(stack);

    if (out.length == 0)
    {
        string_destroy(&out);
        if (absolute)
        {
            return path_clone_view(path_root_view());
        }
        return path_clone_view(path_dot_view());
    }

    return out;
}

String path_resolve(String_View root, String_View rel)
{
    if (path_is_absolute(rel))
    {
        return path_normalize(rel);
    }

    String joined = path_join(root, rel);
    String normalized = path_normalize(string_view(&joined));
    string_destroy(&joined);
    return normalized;
}

String path_lexically_relative(String_View from, String_View to)
{
    String from_n = path_normalize(from);
    String to_n = path_normalize(to);

    if (from_n.chars == NULL || to_n.chars == NULL)
    {
        string_destroy(&from_n);
        string_destroy(&to_n);
        return (String){0};
    }

    if (path_is_absolute(string_view(&from_n)) != path_is_absolute(string_view(&to_n)))
    {
        /* Different rootedness — return normalized target. */
        string_destroy(&from_n);
        return to_n;
    }

    Array* from_parts = path_split(string_view(&from_n));
    Array* to_parts = path_split(string_view(&to_n));

    u64 common = 0;
    u64 min_len = from_parts->length < to_parts->length ? from_parts->length : to_parts->length;
    for (; common < min_len; common++)
    {
        String_View* a = (String_View*)array_get(from_parts, common);
        String_View* b = (String_View*)array_get(to_parts, common);
        if (a == NULL || b == NULL || !string_view_equals(*a, *b))
        {
            break;
        }
    }

    String out = path_string_create_empty(16);
    for (u64 i = common; i < from_parts->length; i++)
    {
        if (out.length > 0)
        {
            path_string_append_char(&out, '/');
        }
        path_string_append_view(&out, path_dotdot_view());
    }

    for (u64 i = common; i < to_parts->length; i++)
    {
        String_View* seg = (String_View*)array_get(to_parts, i);
        if (seg == NULL)
        {
            continue;
        }
        if (out.length > 0)
        {
            path_string_append_char(&out, '/');
        }
        path_string_append_view(&out, *seg);
    }

    array_destroy(from_parts);
    array_destroy(to_parts);
    string_destroy(&from_n);
    string_destroy(&to_n);

    if (out.length == 0)
    {
        string_destroy(&out);
        return path_clone_view(path_dot_view());
    }

    return out;
}

/* --- equality / hash / keys ---------------------------------------------- */

b8 path_equals(String_View a, String_View b)
{
    String na = path_normalize(a);
    String nb = path_normalize(b);
    b8 eq = string_view_equals(string_view(&na), string_view(&nb));
    string_destroy(&na);
    string_destroy(&nb);
    return eq;
}

b8 path_extension_equals(String_View path, const char* ext)
{
    if (ext == NULL)
    {
        return !path_has_extension(path);
    }

    if (ext[0] == '.')
    {
        ext++;
    }

    return path_ascii_iequals(path_extension(path), ext);
}

b8 path_match_extension(String_View path, const char* const* exts, u64 count)
{
    if (exts == NULL)
    {
        return false;
    }

    for (u64 i = 0; i < count; i++)
    {
        if (path_extension_equals(path, exts[i]))
        {
            return true;
        }
    }
    return false;
}

b8 path_is_under(String_View parent, String_View child)
{
    String p = path_normalize(parent);
    String c = path_normalize(child);

    if (p.chars == NULL || c.chars == NULL)
    {
        string_destroy(&p);
        string_destroy(&c);
        return false;
    }

    String_View pv = string_view(&p);
    String_View cv = string_view(&c);

    if (string_view_equals(pv, cv))
    {
        string_destroy(&p);
        string_destroy(&c);
        return true;
    }

    /* parent must be a prefix followed by '/' */
    if (cv.length <= pv.length)
    {
        string_destroy(&p);
        string_destroy(&c);
        return false;
    }

    if (memcmp(cv.chars, pv.chars, pv.length) != 0)
    {
        string_destroy(&p);
        string_destroy(&c);
        return false;
    }

    b8 under = false;
    if (pv.length == 1 && path_is_sep(pv.chars[0]))
    {
        under = true; /* everything is under "/" */
    }
    else if (cv.chars[pv.length] == '/')
    {
        under = true;
    }

    string_destroy(&p);
    string_destroy(&c);
    return under;
}

String_View* path_intern_key(String_View path)
{
    String normalized = path_normalize(path);
    if (normalized.chars == NULL)
    {
        return NULL;
    }

    String_View* key = string_intern(normalized.chars);
    string_destroy(&normalized);
    return key;
}

u64 hash_path(void* key)
{
    return hash_string_view(key);
}

b8 path_view_equals(void* key1, void* key2)
{
    if (key1 == NULL || key2 == NULL)
    {
        return key1 == key2;
    }

    String_View* a = (String_View*)key1;
    String_View* b = (String_View*)key2;
    return string_view_equals(*a, *b);
}

/* --- split / iterate ----------------------------------------------------- */

Array* path_split(String_View path)
{
    Array* parts = arr_create(String_View, Array_Value);
    if (parts == NULL)
    {
        return NULL;
    }

    if (path_is_empty(path))
    {
        return parts;
    }

    u64 root = path_root_end(path);
    u64 i = root;

    /* Skip leading seps already consumed by root. */
    while (i < path.length)
    {
        while (i < path.length && path_is_sep(path.chars[i]))
        {
            i++;
        }
        if (i >= path.length)
        {
            break;
        }

        u64 start = i;
        while (i < path.length && !path_is_sep(path.chars[i]))
        {
            i++;
        }

        String_View seg = path_slice(path, start, i);
        if (!path_is_dot(seg))
        {
            array_push(parts, &seg);
        }
    }

    return parts;
}

void path_foreach_segment(String_View path, Path_Segment_Fn fn, void* user)
{
    if (fn == NULL || path_is_empty(path))
    {
        return;
    }

    u64 root = path_root_end(path);
    u64 i = root;

    while (i < path.length)
    {
        while (i < path.length && path_is_sep(path.chars[i]))
        {
            i++;
        }
        if (i >= path.length)
        {
            break;
        }

        u64 start = i;
        while (i < path.length && !path_is_sep(path.chars[i]))
        {
            i++;
        }

        String_View seg = path_slice(path, start, i);
        if (path_is_dot(seg))
        {
            continue;
        }
        if (!fn(seg, user))
        {
            return;
        }
    }
}

/* --- parser hints -------------------------------------------------------- */

Path_Kind path_guess_kind(String_View path)
{
    static const char* const image_exts[] = {
        "png", "jpg", "jpeg", "bmp", "tga", "gif", "webp", "hdr", "psd"
    };
    static const char* const config_exts[] = {
        "json", "cfg", "ini", "toml", "yaml", "yml"
    };
    static const char* const shader_exts[] = {
        "vert", "frag", "geom", "comp", "glsl", "hlsl", "metal"
    };
    static const char* const mesh_exts[] = {
        "obj", "gltf", "glb", "fbx", "mesh", "dae"
    };

    if (path_match_extension(path, image_exts, sizeof(image_exts) / sizeof(image_exts[0])))
    {
        return PATH_KIND_IMAGE;
    }
    if (path_match_extension(path, config_exts, sizeof(config_exts) / sizeof(config_exts[0])))
    {
        return PATH_KIND_CONFIG;
    }
    if (path_match_extension(path, shader_exts, sizeof(shader_exts) / sizeof(shader_exts[0])))
    {
        return PATH_KIND_SHADER;
    }
    if (path_match_extension(path, mesh_exts, sizeof(mesh_exts) / sizeof(mesh_exts[0])))
    {
        return PATH_KIND_MESH;
    }

    return PATH_KIND_UNKNOWN;
}
