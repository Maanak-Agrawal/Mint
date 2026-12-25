#include"file_center/asset_storage.h"
#include "data_structures/hashmap.h"
#include "data_structures/string.h"
#include"file_center/log.h"
#include <string.h>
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
 *  Walk roots for a relative key. When assets is non-NULL, a joined cache hit
 *  wins immediately (asset written to *out_asset). Otherwise / on miss, first
 *  join that exists on disk is returned. Absolute or empty roots → intern(key).
 */
static String_View* resolve_under_roots(Array* roots, const String_View* key, Hashmap* assets, void** out_asset)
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
        if (assets != NULL && out_asset != NULL)
        {
            *out_asset = hashmap_get(assets, (void*)key);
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

        if (assets != NULL)
        {
            void* hit = hashmap_get(assets, joined_key);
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

    if (assets != NULL && out_asset != NULL)
    {
        *out_asset = hashmap_get(assets, (void*)key);
    }
    return path_intern_key(*key);
}

Asset_Storage asset_storage_create(u64 initial_capacity, const char* label, u64 size, u64 align, Array* search_directories, Asset_Destroy_Fn destructor)
{
    FILE_CENTER_ASSERT(size != 0, "asset_storage_create: 0 size");
    u64 cap = initial_capacity > 0 ? initial_capacity : 32;
    if (label == NULL)
    {
        FILE_CENTER_WARNING("asset_storage_create: NULL label");
        label = "(unnamed)";
    }

    FILE_CENTER_TRACE("asset_storage_create: label='%c' initial_capacity=%u, size=%u align=%u", label, cap, size, align);
    if (search_directories != NULL)
    {
        for (u64 i = 0; i < search_directories->length; i++)
        {
            String_View* search_directory = (String_View*)array_get(search_directories, i);
            FILE_CENTER_TRACE("asset_storage_create: search_directory='%sv'", *search_directory);
        }
    }

    return (Asset_Storage){
        .destructor = destructor,
        .assets = hmap_create(String_View, void*, Hashmap_Referenced, hash_path, path_view_equals),
        .search_directories = search_directories,
        .label = label,
        .asset_size = ALIGN_UP(size, align)
    };
}

void asset_storage_destroy(Asset_Storage* storage)
{
    if (storage == NULL)
    {
        return;
    }

    const char* name = storage->label != NULL ? storage->label : "(unnamed)";
    Hashmap_Iterator assets_it = hashmap_iterator(&storage->assets);
    FILE_CENTER_TRACE("asset_storage_destroy: '%c'", name);
    u16 destroy_count = 0;
    void* asset = hashmap_next(&assets_it).value;
    while (asset != NULL)
    {
        FILE_CENTER_TRACE("asset_storage_destroy: '%c' %p", name, asset);
        storage->destructor(asset, false, false);
        asset = hashmap_next(&assets_it).value;
        destroy_count++;
    }
    FILE_CENTER_TRACE("asset_storage_destroy: '$c' destroyed %u assets", name, destroy_count);
    hashmap_destroy(&storage->assets);

    if (storage->search_directories) { array_destroy(storage->search_directories); }

    *storage = (Asset_Storage){0};
    FILE_CENTER_TRACE("asset_storage_destroy: '%c' complete", name);
}

Asset_Resolved asset_storage_resolve(Asset_Storage* storage, String_View* key)
{
    if (storage == NULL || key == NULL || key->chars == NULL)
    {
        return (Asset_Resolved){0};
    }

    void* asset = hashmap_get(&storage->assets, key);
    void* joined_asset = NULL;
    String_View* resolved = resolve_under_roots(storage->search_directories, key, &storage->assets, &joined_asset);
    if (resolved == NULL)
    {
        return (Asset_Resolved){0};
    }

    if (joined_asset != NULL)
    {
        asset = joined_asset;
    }

    FILE_CENTER_TRACE("%c: resolve '%c' → '%sv' asset=%p", storage->label, *key, resolved->chars, asset);
    return (Asset_Resolved){ .asset = asset, .resolved = resolved };
}

void* asset_storage_get(Asset_Storage* storage, String_View* key)
{
    if (storage == NULL || key == NULL)
    {
        return NULL;
    }

    void* asset = hashmap_get(&storage->assets, key);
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

        asset = hashmap_get(&storage->assets, joined_key);
        if (asset != NULL)
        {
            FILE_CENTER_TRACE("%c: get '%c' hit via search root '%sv'", storage->label, *key, *sd);
            return asset;
        }
    }

    return NULL;
}

void asset_storage_put(Asset_Storage* storage, String_View* key, void* asset)
{
    FILE_CENTER_ASSERT(storage != NULL && key != NULL && asset != NULL, "asset_storage_put: bad args storage=%p key=%p asset=%p", storage, key, asset);

    void* existing = hashmap_get(&storage->assets, key);
    if (existing != NULL)
    {
        if (existing == asset)
        {
            FILE_CENTER_WARNING("%c: Same asset put (no-op)", storage->label); 
            return;
        }
        // in place swap:
        storage->destructor(existing, true, false);
        memcpy(
            existing,
            asset, storage->asset_size
        );
        storage->destructor(asset, false, true);
        FILE_CENTER_TRACE("%c: replaced asset at %sv in hashmap.", storage->label, *key);
    }
    else
    {
        hashmap_put(&storage->assets, key, asset, NULL);
        FILE_CENTER_TRACE("%c: put new asset from '%sv' into hashmap.", storage->label, *key);
    }
}

void* asset_storage_get_or_load(Asset_Storage* storage, String_View* key, Asset_Load_Fn load, void* user)
{
    FILE_CENTER_ASSERT(storage != NULL && key != NULL && load != NULL, "asset_storage_get_or_load: bad args storage=%p key=%p load=%p", storage, key, load);

    void* existing = asset_storage_get(storage, key);
    if (existing != NULL)
    {
        FILE_CENTER_TRACE("%c: cache hit '%sv'", storage->label, *key);
        return existing;
    }

    FILE_CENTER_TRACE("%c: cache miss '%sv' — loading", storage->label, *key);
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
                FILE_CENTER_TRACE("%c: loaded '%sv' from '%sv'", storage->label, *key, *sd);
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
        FILE_CENTER_TRACE("%c: load failed for '%sv'", storage->label, *key);
        return NULL;
    }

    asset_storage_put(storage, key, asset);
    FILE_CENTER_INFO("%c: loaded '%sv'", storage->label, *key);
    return asset;
}

String_View* asset_storage_resolve_path(Array* roots, String_View* key)
{
    return resolve_under_roots(roots, key, NULL, NULL);
}

