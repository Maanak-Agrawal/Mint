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
    Array* search_directories; /* Array of String_View* */
    const char* label; /* for logs, e.g. "Config", "Image" */
} Asset_Storage;

/*
 *  Result of asset_storage_resolve: optional cache hit plus interned FS path.
 *  resolved is NULL only on bad args; otherwise always an interned key suitable
 *  for file_info / open (joined under a search root, or the caller key / CWD).
 */
typedef struct
{
    void* asset;
    String_View* resolved;
} Asset_Resolved;

/*
 *  Create empty storage. initial_capacity 0 → default 32 for the iteration array.
 *  label may be NULL (logged as "asset").
 *  search_directories: optional Array of String_View* roots. On cache miss in
 *  get / get_or_load, bare-name keys (no '/' , '\\', or '|') are joined with
 *  each root (get: alternate lookup keys; get_or_load: load attempts); keys with
 *  separators or '|' use the key as-is. Storage owns the Array (destroyed on destroy).
 *  Shader storage keeps roots for loader-side resolution; pair keys are never joined here.
 */
Asset_Storage asset_storage_create(u64 initial_capacity, const char* label, Array* search_directories);

/*
 *  Lookup by canonical path key. NULL if missing or bad args.
 *  On miss, bare names also try each search-directory join as a cache key
 *  (same bare-name rules as get_or_load).
 */
void* asset_storage_get(Asset_Storage* storage, String_View* key);

/*
 *  Resolve a (possibly relative) key to an interned filesystem path under roots.
 *  Absolute / no roots → intern(key). Relative → first join that exists on disk,
 *  else CWD fallback intern(key). Any relative path (incl. with '/' ) — unlike
 *  get / get_or_load bare-name-only joins. Used by shader open + hotswap.
 */
String_View* asset_storage_resolve_under(Array* roots, String_View* key);

/*
 *  Resolve key against storage->search_directories (any relative, not bare-only).
 *  Prefers a joined cache hit when present; otherwise first existing join on disk;
 *  else CWD fallback. asset may be NULL when only the path is needed (hotswap
 *  file_info). Bad args → {NULL, NULL}.
 */
Asset_Resolved asset_storage_resolve(Asset_Storage* storage, String_View* key);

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
