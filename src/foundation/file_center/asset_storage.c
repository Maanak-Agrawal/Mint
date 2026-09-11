#include"file_center/asset_storage.h"
#include "data_structures/string.h"
#include"file_center/log.h"
#include"platform/file.h"
#include"util/path.h"

/*
 *  Bare filenames (no '/', '\\', or '|') may be joined with search roots.
 *  '|' is excluded so shader pair keys are never treated as bare names.
 */
static b8 asset_key_is_bare(const String_View* key)
{
    if (key == NULL || key->chars == NULL)
    {
        return false;
    }

    for (u64 i = 0; i < key->length; i++)
    {
        char c = key->chars[i];
        if (c == '/' || c == '\\' || c == '|')
        {
            return false;
        }
    }
    return true;
}

/*
 *  Walk roots for a relative key. When by_key is non-NULL, a joined cache hit
 *  wins immediately (asset written to *out_asset). Otherwise / on miss, first
 *  join that exists on disk is returned. Absolute or empty roots → intern(key).
 */
static String_View* resolve_under_roots(
    Array* roots,
    const String_View* key,
    Hashmap* by_key,
    void** out_asset
)
{
    if (out_asset != NULL)
    {
        *out_asset = NULL;
    }

    if (key == NULL || key->chars == NULL)
    {
        return NULL;
    }

    if (path_is_absolute(*key) || roots == NULL || roots->length == 0)
    {
        if (by_key != NULL && out_asset != NULL)
        {
            *out_asset = hashmap_get(by_key, (void*)key);
        }
        return path_intern_key(*key);
    }

    String_View* first_existing = NULL;
    for (u64 i = 0; i < roots->length; i++)
    {
        String_View* root = (String_View*)array_get(roots, i);
        if (root == NULL || root->chars == NULL)
        {
            continue;
        }

        String joined = path_join(*root, *key);
        if (joined.chars == NULL)
        {
            continue;
        }

        String_View* joined_key = path_intern_key(string_view(&joined));
        string_destroy(&joined);
        if (joined_key == NULL)
        {
            continue;
        }

        if (by_key != NULL)
        {
            void* hit = hashmap_get(by_key, joined_key);
            if (hit != NULL)
            {
                if (out_asset != NULL)
                {
                    *out_asset = hit;
                }
                return joined_key;
            }
        }

        File_Info info = file_info(joined_key->chars);
        if (info.exists && first_existing == NULL)
        {
            first_existing = joined_key;
        }
    }

    if (first_existing != NULL)
    {
        return first_existing;
    }

    if (by_key != NULL && out_asset != NULL)
    {
        *out_asset = hashmap_get(by_key, (void*)key);
    }
    return path_intern_key(*key);
}

String_View* asset_storage_resolve_under(Array* roots, String_View* key)
{
    return resolve_under_roots(roots, key, NULL, NULL);
}

Asset_Resolved asset_storage_resolve(Asset_Storage* storage, String_View* key)
{
    if (storage == NULL || key == NULL || key->chars == NULL)
    {
        return (Asset_Resolved){0};
    }

    void* asset = hashmap_get(&storage->by_key, key);
    void* joined_asset = NULL;
    String_View* resolved = resolve_under_roots(
        storage->search_directories,
        key,
        &storage->by_key,
        &joined_asset
    );
    if (resolved == NULL)
    {
        return (Asset_Resolved){0};
    }

    if (joined_asset != NULL)
    {
        asset = joined_asset;
    }

    FILE_CENTER_TRACE(
        "%c: resolve '%c' → '%c' asset=%p",
        storage->label, key->chars, resolved->chars, asset
    );
    return (Asset_Resolved){ .asset = asset, .resolved = resolved };
}

Asset_Storage asset_storage_create(u64 initial_capacity, const char* label, Array* search_directories)
{
    u64 cap = initial_capacity > 0 ? initial_capacity : 32;
    if (label == NULL)
    {
        FILE_CENTER_WARNING("asset_storage_create: NULL label");
        label = "(unnamed)";
    }

    FILE_CENTER_TRACE(
        "asset_storage_create: label='%c' initial_capacity=%u",
        label, cap
    );
    if (search_directories != NULL)
    {
        for (u64 i = 0; i < search_directories->length; i++)
        {
            String_View* search_directory = (String_View*)array_get(search_directories, i);
            FILE_CENTER_TRACE("asset_storage_create: search_directory='%sv'", *search_directory);
        }
    }

    return (Asset_Storage){
        .by_key = hmap_create(String_View, void*, Hashmap_Referenced, hash_path, path_view_equals),
        .all = arr_create_reserve(void*, Array_Reference, cap),
        .search_directories = search_directories,
        .label = label
    };
}

void* asset_storage_get(Asset_Storage* storage, String_View* key)
{
    if (storage == NULL || key == NULL)
    {
        return NULL;
    }

    void* asset = hashmap_get(&storage->by_key, key);
    if (asset != NULL)
    {
        return asset;
    }

    /*
     *  Same search-root walk as get_or_load: bare name → try each join as a
     *  cache key so a full-path entry is visible under its bare filename.
     */
    if (!asset_key_is_bare(key) || storage->search_directories == NULL)
    {
        return NULL;
    }

    for (u64 i = 0; i < storage->search_directories->length; i++)
    {
        String_View* sd = (String_View*)array_get(storage->search_directories, i);
        if (sd == NULL || sd->chars == NULL)
        {
            continue;
        }

        String path = path_join(*sd, *key);
        if (path.chars == NULL)
        {
            continue;
        }

        String_View* joined_key = path_intern_key(string_view(&path));
        string_destroy(&path);
        if (joined_key == NULL)
        {
            continue;
        }

        asset = hashmap_get(&storage->by_key, joined_key);
        if (asset != NULL)
        {
            FILE_CENTER_TRACE(
                "%c: get '%c' hit via search root '%sv'",
                storage->label, key->chars, *sd
            );
            return asset;
        }
    }

    return NULL;
}

void asset_storage_put(Asset_Storage* storage, String_View* key, void* asset)
{
    if (storage == NULL || key == NULL || asset == NULL)
    {
        FILE_CENTER_ERROR("asset_storage_put: bad args storage=%p key=%p asset=%p", storage, key, asset);
        return;
    }

    void* existing = hashmap_get(&storage->by_key, key);
    hashmap_put(&storage->by_key, key, asset, NULL);
    if (existing == NULL)
    {
        array_push(storage->all, asset);
        FILE_CENTER_TRACE(
            "%c: put '%c' (new, all length=%u)",
            storage->label, key->chars, storage->all->length
        );
    }
    else if (existing != asset)
    {
        // Replace the orphaned pointer in `all` so destroy runs once.
        for (u64 i = 0; i < storage->all->length; i++)
        {
            if (array_get(storage->all, i) == existing)
            {
                array_set(storage->all, asset, i);
                FILE_CENTER_TRACE(
                    "%c: put '%c' (replaced existing at index %u)",
                    storage->label, key->chars, i
                );
                break;
            }
        }
    }
    else
    {
        FILE_CENTER_TRACE("%c: put '%c' (same pointer, no-op)", storage->label, key->chars);
    }
}

void* asset_storage_get_or_load(Asset_Storage* storage, String_View* key, Asset_Load_Fn load, void* user)
{
    if (storage == NULL || key == NULL || load == NULL)
    {
        FILE_CENTER_ERROR("asset_storage_get_or_load: bad args storage=%p key=%p load=%p", storage, key, load);
        return NULL;
    }

    void* existing = asset_storage_get(storage, key);
    if (existing != NULL)
    {
        FILE_CENTER_TRACE("%c: cache hit '%c'", storage->label, key->chars);
        return existing;
    }

    FILE_CENTER_TRACE("%c: cache miss '%c' — loading", storage->label, key->chars);

    void* asset = NULL;
    if (asset_key_is_bare(key) && storage->search_directories != NULL)
    {
        for (u64 i = 0; i < storage->search_directories->length; i++)
        {
            String_View* sd = (String_View*)array_get(storage->search_directories, i);
            String path = path_join(*sd, *key);
            if (path.chars == NULL)
            {
                continue;
            }
            String_View path_view = string_view(&path);
            asset = load(&path_view, user);
            string_destroy(&path);
            if (asset != NULL)
            {
                FILE_CENTER_TRACE("%c: loaded '%c' from '%sv'", storage->label, key->chars, *sd);
                break;
            }
        }
    }
    else
    {
        asset = load(key, user);
    }

    if (asset == NULL)
    {
        FILE_CENTER_TRACE("%c: load failed for '%c'", storage->label, key->chars);
        return NULL;
    }

    asset_storage_put(storage, key, asset);
    FILE_CENTER_INFO("%c: loaded '%c'", storage->label, key->chars);
    return asset;
}

void asset_storage_destroy(Asset_Storage* storage, Asset_Destroy_Fn destroy_fn)
{
    if (storage == NULL)
    {
        return;
    }

    const char* name = storage->label != NULL ? storage->label : "(unnamed)";
    u64 count = storage->all != NULL ? storage->all->length : 0;
    FILE_CENTER_TRACE("asset_storage_destroy: '%c' (%u assets)", name, count);

    if (storage->search_directories)
    {
        array_destroy(storage->search_directories);
    }

    for (u64 i = 0; i < count; i++)
    {
        void* asset = array_get(storage->all, i);
        FILE_CENTER_TRACE("asset_storage_destroy: '%c' asset[%u]=%p", name, i, asset);
        if (asset == NULL)
        {
            FILE_CENTER_WARNING("asset_storage_destroy: NULL '%c' at index %u", name, i);
            continue;
        }
        if (destroy_fn != NULL)
        {
            destroy_fn(asset);
        }
    }
    array_destroy(storage->all);
    storage->all = NULL;

    hashmap_destroy(&storage->by_key);
    *storage = (Asset_Storage){0};
    FILE_CENTER_TRACE("asset_storage_destroy: '%c' complete", name);
}
