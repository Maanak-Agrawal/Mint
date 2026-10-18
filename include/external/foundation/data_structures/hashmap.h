#pragma once
#include"core/types.h"
#include"core/memory_context.h"
#include"allocators/arena_list.h"

/*
 *  Key hash / equality callbacks for Hashmap.
 *  NULL equals → memcmp of key_size bytes.
 */
typedef u64 (*hashfn)(void* key);
typedef b8 (*equalsfn)(void* key1, void* key2);


typedef struct Entry Entry;

/*
 *  Key/value ownership for Hashmap.
 *  Hashmap_Referenced: stores caller pointers; destroy does not free them.
 *  Hashmap_Owned:      arena_list-copies key/value bytes; destroy frees all copies via arena.
 *  No mixed ownership (owned keys with referenced values, etc.).
 */
typedef enum
{
    Hashmap_Referenced,
    Hashmap_Owned,
} Hashmap_Ownership;

/*
 *  Open-addressing Robin Hood hashmap (by value).
 *  Entry buckets live on Freelist; owned payloads on Arena_List.
 *  key_size / value_size are copy widths in owned mode.
 */
typedef struct 
{
    Freelist* heap;
    Arena_List arena;
    Hashmap_Ownership ownership;
    hashfn hash;
    equalsfn equals;
    u64 key_size;
    u64 key_alignment;
    u64 value_size;
    u64 value_alignment;
    u64 length;
    u64 capacity;

    Entry* entries;
} Hashmap;

typedef struct
{
    Hashmap* hashmap;
    u64 cur;
} Hashmap_Iterator;

typedef struct
{
    void* key;
    void* value;
} Key_Value;

/*
 *  Create on memory_context.persistent_heap.
 *  Tkey/Tvalue set sizeof/alignof (owned copy width). For C strings prefer char* + Referenced.
 */
#define hmap_create(Tkey, Tvalue, mode, hash, equals) (hashmap_create(memory_context.persistent_heap, (mode), sizeof(Tkey), alignof(Tkey), sizeof(Tvalue), alignof(Tvalue), (hash), (equals)))

/*
 *  Same as hmap_create with a caller-supplied freelist.
 */
#define hmap_create_heap(Tkey, Tvalue, mode, heap, hash, equals) (hashmap_create((heap), (mode), sizeof(Tkey), alignof(Tkey), sizeof(Tvalue), alignof(Tvalue), (hash), (equals)))


/*
 *  Returns a Hashmap by value. Owned mode creates an Arena_List for key/value copies.
 *  On entry alloc failure returns a zeroed Hashmap (entries == NULL); safe to destroy.
 */
Hashmap hashmap_create(Freelist* heap, Hashmap_Ownership ownership, const u64 key_size, const u64 key_alignment, const u64 value_size, const u64 value_alignment, hashfn hash, equalsfn equals);

/*
 *  Owned: destroys the arena (all key/value copies). Referenced: does not free keys/values.
 *  Frees the Entry buffer. Nested resources inside owned value structs remain the caller's job.
 */
void hashmap_destroy(Hashmap* hashmap);

/*
 *  Inserts or updates. On key hit, out (if non-NULL) receives the previous value pointer.
 *  Grows (×2) when length >= capacity * load; rehash preserves owned pointers.
 */
void hashmap_put(Hashmap* hashmap, void* key, void* value, void* out);

/*
 *  Returns the value pointer for key, or NULL if missing.
 *  Owned: pointer into arena memory (stable until destroy).
 */
void* hashmap_get(Hashmap* hashmap, void* key);

/*
 *  Removes key. If out is non-NULL, writes the removed value pointer (or NULL if missing).
 *  Owned mode does not reclaim arena bytes for the removed slot until destroy.
 */
void hashmap_remove(Hashmap* hashmap, void* key, void* out);

/*
 *  Marks all slots unoccupied and sets length to 0.
 *  Owned arena is retained (payload bytes not reclaimed until destroy).
 */
void hashmap_clear(Hashmap* hashmap);

/*
 *  True if key is present.
 */
b8 hashmap_contains_key(Hashmap* hashmap, void* key);

/*
 *  True if any occupied entry's value pointer equals value (pointer identity, not deep compare).
 */
b8 hashmap_contains_value(Hashmap* hashmap, void* value);

/*
 *  True if length == 0 (NULL hashmap treated as empty).
 */
b8 hashmap_empty(Hashmap* hashmap);

Hashmap_Iterator hashmap_iterator(Hashmap* hashmap);
Key_Value hashmap_next(Hashmap_Iterator* iterator);
