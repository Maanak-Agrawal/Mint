#include"file_center/asset_storage.h"
#include"file_center/log.h"
#include"util/path.h"

Asset_Storage asset_storage_create(u64 initial_capacity, const char* label)
{
    u64 cap = initial_capacity > 0 ? initial_capacity : 32;
    return (Asset_Storage){
        .by_key = hmap_create(String_View, void*, Hashmap_Referenced, hash_path, path_view_equals),
        .all = arr_create_reserve(void*, Array_Reference, cap),
        .label = label != NULL ? label : "asset"
    };
}

void* asset_storage_get(Asset_Storage* storage, String_View* key)
{
    if (storage == NULL || key == NULL)
    {
        return NULL;
    }
    return hashmap_get(&storage->by_key, key);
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
    }
    else if (existing != asset)
    {
        // Replace the orphaned pointer in `all` so destroy runs once.
        for (u64 i = 0; i < storage->all->length; i++)
        {
            if (array_get(storage->all, i) == existing)
            {
                array_set(storage->all, asset, i);
                break;
            }
        }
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
        return existing;
    }

    void* asset = load(key, user);
    if (asset == NULL)
    {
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

    const char* name = storage->label != NULL ? storage->label : "asset";

    if (storage->all != NULL)
    {
        for (u64 i = 0; i < storage->all->length; i++)
        {
            void* asset = array_get(storage->all, i);
            if (asset == NULL)
            {
                FILE_CENTER_WARNING("asset_storage_destroy: NULL %c at index %u", name, i);
                continue;
            }
            if (destroy_fn != NULL)
            {
                destroy_fn(asset);
            }
        }
        array_destroy(storage->all);
        storage->all = NULL;
    }

    hashmap_destroy(&storage->by_key);
    *storage = (Asset_Storage){0};
}
