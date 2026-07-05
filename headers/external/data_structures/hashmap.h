#pragma once
#include"core/types.h"
#include"core/memory_context.h"
#include"allocators/arena_list.h"

typedef u64 (*hashfn)(void* key);
typedef b8 (*equalsfn)(void* key1, void* key2);


typedef struct Entry Entry;

typedef enum
{
    Hashmap_Referenced,
    Hashmap_Owned,
} Hashmap_Ownership;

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

#define hmap_create(Tkey, Tvalue, mode, hash, equals) (hashmap_create(memory_context.persistent_heap, (mode), sizeof(Tkey), alignof(Tkey), sizeof(Tvalue), alignof(Tvalue), (hash), (equals)))
#define hmap_create_heap(Tkey, Tvalue, mode, heap, hash, equals) (hashmap_create((heap), (mode), sizeof(Tkey), alignof(Tkey), sizeof(Tvalue), alignof(Tvalue), (hash), (equals)))


Hashmap hashmap_create(Freelist* heap, Hashmap_Ownership ownership, const u64 key_size, const u64 key_alignment, const u64 value_size, const u64 value_alignment, hashfn hash, equalsfn equals);
// To avoid memory leaks, Entries must be traversed and freed before calling destroy
void hashmap_destroy(Hashmap* hashmap);

void hashmap_put(Hashmap* hashmap, void* key, void* value, void* out);
void* hashmap_get(Hashmap* hashmap, void* key);
void hashmap_remove(Hashmap* hashmap, void* key, void* out);
void hashmap_clear(Hashmap* hashmap);
b8 hashmap_contains_key(Hashmap* hashmap, void* key);
b8 hashmap_contains_value(Hashmap* hashmap, void* value);
b8 hashmap_empty(Hashmap* hashmap);
