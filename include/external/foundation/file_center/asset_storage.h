#pragma once
#include"core/types.h"
#include"data_structures/array.h"
#include"data_structures/hashmap.h"
#include"data_structures/string.h"

/*
 *  Path-keyed asset registry: interned String_View* → void* plus iteration list.
 *  Used by File Center for files / configs / images / shaders / meshes.
 *  Does not free payloads unless destroy_fn is passed to asset_storage_destroy.
 */

typedef void (*Asset_Destroy_Fn)(void* asset);

/*
 *  Build a new asset for `key`. Return NULL on failure (caller logs).
 */
typedef void* (*Asset_Load_Fn)(String_View* key, void* user);

typedef struct
{
    Hashmap by_key;
    Array* all;
    const char* label; /* for logs, e.g. "Config", "Image" */
} Asset_Storage;

/*
 *  Create empty storage. initial_capacity 0 → default 32 for the iteration array.
 *  label may be NULL (logged as "asset").
 */
Asset_Storage asset_storage_create(u64 initial_capacity, const char* label);

/*
 *  Lookup by canonical path key. NULL if missing or bad args.
 */
void* asset_storage_get(Asset_Storage* storage, String_View* key);

/*
 *  Register asset under key. New key → append to `all`.
 *  Same key with a different pointer → replace the entry in `all` (no double-destroy).
 *  Ignores NULL storage/key/asset (logs error).
 */
void asset_storage_put(Asset_Storage* storage, String_View* key, void* asset);

/*
 *  Cache hit → return existing. Else call load(key, user); on success put + log loaded.
 *  Returns NULL if load fails (load should log details) or args are bad.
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
