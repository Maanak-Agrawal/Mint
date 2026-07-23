#include"file_center/internal/file_center_priv.h"
#include"file_center/log.h"
#include"util/path.h"

b8 fc_path_ok(const char* caller, const char* path, const char* label)
{
    if (path == NULL || path[0] == '\0')
    {
        FILE_CENTER_ERROR("%c: %c is NULL or empty", caller, label);
        return false;
    }
    return true;
}

String_View* fc_path_key(const char* caller, const char* path)
{
    if (!fc_path_ok(caller, path, "path"))
    {
        return NULL;
    }

    String_View* key = path_intern_key(path_from_cstr(path));
    if (key == NULL)
    {
        FILE_CENTER_ERROR("%c: failed to intern path key", caller);
        return NULL;
    }
    FILE_CENTER_TRACE("%c: path key '%c'", caller, key->chars);
    return key;
}

/*
 *  Copy search-dir String_Views into interned storage so they outlive the
 *  temporary boot Config (yyjson doc) that produced them.
 *  Destroys `dirs` (may be NULL). Returns NULL if dirs is NULL/empty/failed.
 */
Array* fc_own_search_dirs(Array* dirs)
{
    if (dirs == NULL)
    {
        return NULL;
    }

    Array* owned = arr_create_reserve(String_View, Array_Value, dirs->length > 0 ? dirs->length : 1);
    if (owned == NULL)
    {
        array_destroy(dirs);
        return NULL;
    }

    for (u64 i = 0; i < dirs->length; i++)
    {
        String_View* sv = (String_View*)array_get(dirs, i);
        if (sv == NULL || sv->chars == NULL || sv->length == 0)
        {
            continue;
        }
        String_View* interned = path_intern_key(*sv);
        if (interned == NULL)
        {
            FILE_CENTER_ERROR("file_center_init: failed to intern search directory");
            continue;
        }
        array_push(owned, interned);
    }

    array_destroy(dirs);
    if (owned->length == 0)
    {
        array_destroy(owned);
        return NULL;
    }
    return owned;
}


