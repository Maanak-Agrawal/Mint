#include<string.h>
#include"data_structures/hashmap.h"
#include "allocators/arena_list.h"
#include"core/logger.h"
#include "core/memory.h"
#include "core/virtual_memory.h"

struct Entry
{
    u64 hash;
    u64 probe;
    void* value;
    void* key;
    b8 occupied;
};

#ifndef HASHMAP_BASE_CAPACITY
    #define HASHMAP_BASE_CAPACITY 8
#endif

#ifndef HASHMAP_LOAD
    #define HASHMAP_LOAD 0.75
#endif

#define entry_size sizeof(Entry)
#define entry_alignment alignof(Entry)

Hashmap hashmap_create(Freelist* heap, Hashmap_Ownership ownership, const u64 key_size, const u64 key_alignment, const u64 value_size, const u64 value_alignment, hashfn hash, equalsfn equals)
{
    DATA_STRUCTURE_LOG(
        "Creating hashmap on heap %p\n"
        "\tKey size: %u\n"
        "\tKey alignment: %u\n"
        "\tValue size: %u\n"
        "\tValue alignment: %u\n"
        "\tInitial capacity: %u\n"
        "\tHash fn: %p\n"
        "\tEquals fn: %p",
        heap, key_size, key_alignment, value_size, value_alignment, HASHMAP_BASE_CAPACITY, hash, equals
    );

    Hashmap hashmap = (Hashmap){
        .heap = heap,
        .ownership = ownership,
        .hash = hash,
        .equals = equals,
        .key_size = key_size,
        .key_alignment = key_alignment,
        .value_size = value_size,
        .value_alignment = value_alignment,
        .length = 0,
        .capacity = HASHMAP_BASE_CAPACITY,
    };


    if (ownership == Hashmap_Owned)
    {
        hashmap.arena = arena_list_create(entry_size * hashmap.capacity, vm_page_size());
    }
    else 
    {
        hashmap.arena = (Arena_List){0}; 
    }

    hashmap.entries = (Entry*)(freelist_alloc(heap, entry_size * hashmap.capacity, entry_alignment, MINT_ALLOCATION_ZERO));
    if (hashmap.entries == NULL)
    {
        DATA_STRUCTURE_LOG(
            "Hashmap failed to allocate entries buffer on heap %p (%u entries, %u bytes each)",
            heap, hashmap.capacity, entry_size
        );
        return (Hashmap){0};
    }

    DATA_STRUCTURE_LOG(
        "Hashmap entries %p initialized\n"
        "\tCapacity: %u\n"
        "\tLength: %u",
        hashmap.entries, hashmap.capacity, hashmap.length
    );

    return hashmap;
}

void hashmap_destroy(Hashmap *hashmap)
{
    if (hashmap == NULL)
    {
        DATA_STRUCTURE_LOG("hashmap_destroy called with NULL hashmap");
        return;
    }

    DATA_STRUCTURE_LOG(
        "Destroying hashmap %p\n"
        "\tEntries at %p\n"
        "\tLength: %u\n"
        "\tCapacity: %u",
        hashmap, hashmap->entries, hashmap->length, hashmap->capacity
    );

    if (hashmap->ownership == Hashmap_Owned)
    {
        arena_list_destroy(&hashmap->arena);
    }
    freelist_free(hashmap->heap, (b8*)hashmap->entries);
}

Entry create_entry(Hashmap* hashmap, void* key, void* value)
{
    Entry entry;
    if (hashmap->ownership == Hashmap_Owned)
    {
        void* copykey = arena_list_alloc(&hashmap->arena, hashmap->key_size, hashmap->key_alignment, MINT_ALLOCATION_ZERO);
        memcpy(copykey, key, hashmap->key_size); 
        void* copyvalue = arena_list_alloc(&hashmap->arena, hashmap->value_size, hashmap->value_alignment, MINT_ALLOCATION_ZERO);
        memcpy(copyvalue, value, hashmap->value_size);

        entry = (Entry){
            .hash = hashmap->hash(key),
            .key = copykey,
            .value = copyvalue,
            .probe = 0,
            .occupied = true
        };
    }
    else if (hashmap->ownership == Hashmap_Referenced)
    {
        entry = (Entry){
            .hash = hashmap->hash(key),
            .key = key,
            .value = value,
            .probe = 0,
            .occupied = true
        };
    }

    return entry;
}

// internal function containing algorithm
void hashmap_insert(Hashmap* hashmap, Entry entry, void* out)
{

    u64 idx = entry.hash & (hashmap->capacity - 1);

    while (true)
    {
        Entry* cur = &hashmap->entries[idx];

        if (!cur->occupied)
        {
            *cur = entry;
            hashmap->length++;
            break;
        }

        if (entry.hash == cur->hash && hashmap->equals(entry.key, cur->key))
        {
            if (out != NULL)
            {
                *((void**)out) = cur->value;
            }
            cur->value = entry.value;
            break;
        }

        if (cur->probe < entry.probe)
        {
            Entry temp = *cur;
            *cur = entry;
            entry = temp;
        }

        idx = (idx + 1) & (hashmap->capacity - 1);
        entry.probe++;
    }
}

void hashmap_put(Hashmap *hashmap, void *key, void *value, void *out)
{
    if (hashmap == NULL || key == NULL || value == NULL)
    {
        DATA_STRUCTURE_LOG(
            "hashmap_put failed: hashmap=%p key=%p value=%p",
            hashmap, key, value
        );
        return;
    }

    if (hashmap->length >= hashmap->capacity * HASHMAP_LOAD)
    {
        u64 old_capacity = hashmap->capacity;
        hashmap->capacity <<= 1;

        Entry* old_entries = hashmap->entries;
        Entry* new_entries = (Entry*)(freelist_alloc(hashmap->heap, entry_size * hashmap->capacity, entry_alignment, MINT_ALLOCATION_ZERO));
        if (new_entries == NULL)
        {
            DATA_STRUCTURE_LOG(
                "Hashmap %p failed to grow from capacity %u to %u during put",
                hashmap, old_capacity, hashmap->capacity
            );
            return;
        }

        hashmap->entries = new_entries;
        for (u64 i = 0; i < old_capacity; i++)
        {
            Entry entry = old_entries[i];
            if (entry.occupied)
            {
                hashmap_insert(hashmap, entry, NULL);
            }
        }

        freelist_free(hashmap->heap, (b8*)old_entries);
        DATA_STRUCTURE_LOG(
            "Hashmap %p grew from capacity %u to %u during put\n"
            "\tEntries reallocated %p -> %p",
            hashmap, old_capacity, hashmap->capacity, old_entries, hashmap->entries
        );
    }

    hashmap_insert(hashmap, create_entry(hashmap, key, value), out);
}

void* hashmap_get(Hashmap* hashmap, void* key)
{
    if (hashmap == NULL || key == NULL)
    {
        DATA_STRUCTURE_LOG(
            "hashmap_get failed: hashmap=%p key=%p",
            hashmap, key
        );
        return NULL;
    }

    u64 hash = hashmap->hash(key);
    u64 idx = hash & (hashmap->capacity - 1);
    u64 start = idx;
    u64 probe = 0;
    do
    {
        Entry* cur = &hashmap->entries[idx];
        if (!cur->occupied)
        {
            return NULL;
        }
        if (cur->probe < probe)
        {
            return NULL;
        }

        if (cur->hash == hash && hashmap->equals(key, cur->key))
        {
            return cur->value;
        }
        idx = (idx + 1) & (hashmap->capacity - 1);
        probe++;
    } while (idx != start); 

    return NULL;
}

void hashmap_remove(Hashmap* hashmap, void *key, void *out)
{
    if (hashmap == NULL || key == NULL)
    {
        DATA_STRUCTURE_LOG(
            "hashmap_remove failed: hashmap=%p key=%p",
            hashmap, key
        );
        if (out != NULL)
        {
            *((void**)out) = NULL;
        }
        return;
    }

    u64 hash = hashmap->hash(key);
    u64 idx = hash & (hashmap->capacity - 1);

    while (true)
    {
        Entry* cur = &hashmap->entries[idx];

        if (!cur->occupied)
        {
            return;
        }

        if (cur->hash == hash && hashmap->equals(key, cur->key))
        {
            break;
        }

        if (cur->probe== 0)
        {
            return;
        }

        idx = (idx + 1) & (hashmap->capacity - 1);
    }

    hashmap->entries[idx].occupied = false;
    hashmap->length--;
    if (out != NULL)
    {
        *((void**)(out)) = hashmap->entries[idx].value;
    }

    u64 next = (idx + 1) & (hashmap->capacity - 1);
    while (hashmap->entries[next].occupied && hashmap->entries[next].probe > 0)
    {
        hashmap->entries[idx] = hashmap->entries[next];
        hashmap->entries[idx].probe--;

        hashmap->entries[next].occupied = false;
        idx = next;
        next = (next + 1) & (hashmap->capacity - 1);
    }
}

void hashmap_clear(Hashmap* hashmap)
{
    if (hashmap == NULL)
    {
        DATA_STRUCTURE_LOG("hashmap_clear called with NULL hashmap");
        return;
    }

    u64 cleared_length = hashmap->length;
    for (u64 i = 0; i < hashmap->capacity; i++)
    {
        hashmap->entries[i].occupied = false;
    }
    hashmap->length = 0;

    DATA_STRUCTURE_LOG(
        "Hashmap %p cleared %u entries (length now 0, capacity %u)",
        hashmap, cleared_length, hashmap->capacity
    );
}

b8 hashmap_contains_key(Hashmap* hashmap, void* key)
{
    if (hashmap == NULL || key == NULL)
    {
        DATA_STRUCTURE_LOG(
            "hashmap_contains_key failed: hashmap=%p key=%p",
            hashmap, key
        );
        return false;
    }

    u64 hash = hashmap->hash(key);
    u64 idx = hash & (hashmap->capacity - 1);
    u64 probe = 0;
    while (true)
    {
        Entry* cur = &hashmap->entries[idx];

        if (!cur->occupied)
        {
            return false;
        }

        if (cur->probe < probe)
        {
            return false;
        }

        if (cur->hash == hash && hashmap->equals(cur->key, key))
        {
            return true;
        }

        probe++;
        idx = (idx + 1) & (hashmap->capacity - 1);
    }

    return false;
}

b8 hashmap_contains_value(Hashmap* hashmap, void* value)
{
    if (hashmap == NULL || value == NULL)
    {
        DATA_STRUCTURE_LOG(
            "hashmap_contains_value failed: hashmap=%p value=%p",
            hashmap, value
        );
        return false;
    }

    for (u64 i = 0; i < hashmap->capacity; i++)
    {
        if (hashmap->entries[i].value == value) 
        {
            return true;
        }
    }

    return false;
}

b8 hashmap_empty(Hashmap* hashmap)
{
    if (hashmap == NULL)
    {
        DATA_STRUCTURE_LOG("hashmap_empty called with NULL hashmap");
        return true;
    }
    return hashmap->length == 0;
}
