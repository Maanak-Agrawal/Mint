#pragma once
#include"core/types.h"
#include"data_structures/array.h"
#include"data_structures/hashmap.h"
#include"data_structures/string.h"

/*
 *  Path-keyed asset registry: interned String_View* → void* plus iteration list.
 *  Used by File Center for files / configs / images / shaders / meshes.
 *  Storage does not free asset payloads unless destroy_fn is passed to shutdown.
 */

typedef void (*Asset_Destroy_Fn)(void* asset);

/* Build a new asset for `key`. Return NULL on failure (errors logged by caller). */
typedef void* (*Asset_Load_Fn)(String_View* key, void* user);

typedef struct
{
    Hashmap by_key;
    Array* all;
    const char* label; /* for logs, e.g. "Config", "Image" */
} Asset_Storage;

Asset_Storage asset_storage_create(u64 initial_capacity, const char* label);

/*
 *  Lookup by canonical path key. NULL if missing.
 */
void* asset_storage_get(Asset_Storage* storage, String_View* key);

/*
 *  Register asset under key and append to iteration list.
 *  Caller must ensure key is not already present (or accept overwrite semantics
 *  of hashmap_put without removing the old entry from `all`).
 */
void asset_storage_put(Asset_Storage* storage, String_View* key, void* asset);

/*
 *  Cache hit → return existing. Else call load(key, user); on success put + log loaded.
 *  Returns NULL if load fails (load should log details).
 */
void* asset_storage_get_or_load(
    Asset_Storage* storage,
    String_View* key,
    Asset_Load_Fn load,
    void* user
);

/*
 *  Walk `all`, call destroy_fn on each non-NULL entry, then destroy containers.
 *  destroy_fn may be NULL (entries are not freed — only the containers).
 */
void asset_storage_destroy(Asset_Storage* storage, Asset_Destroy_Fn destroy_fn);
