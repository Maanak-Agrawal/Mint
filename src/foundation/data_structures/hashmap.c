#include<string.h>
#include"data_structures/hashmap.h"
#include "allocators/arena_list.h"
#include"core/logger.h"
#include "core/memory.h"
#include "platform/virtual_memory.h"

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

static const char* hashmap_ownership_str(Hashmap_Ownership ownership)
{
    switch (ownership)
    {
        case Hashmap_Referenced: return "Referenced";
        case Hashmap_Owned: return "Owned";
        default: return "Unknown";
    }
}

Hashmap hashmap_create(Freelist* heap, Hashmap_Ownership ownership, const u64 key_size, const u64 key_alignment, const u64 value_size, const u64 value_alignment, hashfn hash, equalsfn equals)
{
    DATASTRUCTURE_TRACE(
        "Creating hashmap on heap=%p ownership=%c key_size=%u key_alignment=%u value_size=%u value_alignment: %u initial_capacity=%u hash_fn=%p equals_fn=%p",
        heap, hashmap_ownership_str(ownership), key_size, key_alignment, value_size, value_alignment, HASHMAP_BASE_CAPACITY, hash, equals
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
        u64 page = vm_page_size();
        u64 arena_reserve = entry_size * hashmap.capacity;
        if (arena_reserve < page)
        {
            arena_reserve = page;
        }
        hashmap.arena = arena_list_create(arena_reserve, page);
        DATASTRUCTURE_TRACE(
            "Hashmap owned arena initialized head_node=%p",
            hashmap.arena.head
        );
    }
    else 
    {
        hashmap.arena = (Arena_List){0}; 
    }

    hashmap.entries = (Entry*)(freelist_alloc(heap, entry_size * hashmap.capacity, entry_alignment, MINT_ALLOCATION_ZERO));
    DATASTRUCTURE_ASSERT(hashmap.entries != NULL, "hashmap failed to allocate 'entries' buffer on heap=%p (%u entries * %u bytes)", heap, hashmap.capacity, entry_size);
    DATASTRUCTURE_TRACE(
        "Hashmap initialized entries=%p capacity=%u length=%u",
        hashmap.entries, hashmap.capacity, hashmap.length
        );

    return hashmap;
}

void hashmap_destroy(Hashmap* hashmap)
{
    DATASTRUCTURE_ASSERT(hashmap != NULL, "hashmap_destroy called with NULL hashmap");
    DATASTRUCTURE_TRACE(
        "Destroying hashmap=%p ownership=%c entries=%p length=%u capacity=%u",
        hashmap, hashmap_ownership_str(hashmap->ownership), hashmap->entries, hashmap->length, hashmap->capacity
    );

    if (hashmap->ownership == Hashmap_Owned)
    {
        DATASTRUCTURE_TRACE(
            "Hashmap %p destroying owned arena (head node %p)",
            hashmap, hashmap->arena.head
        );
        arena_list_destroy(&hashmap->arena);
    }

    freelist_free(hashmap->heap, (b8*)hashmap->entries);
    hashmap->entries = NULL;
    hashmap->length = 0;
    hashmap->capacity = 0;
}

static b8 create_entry(Hashmap* hashmap, void* key, void* value, Entry* out)
{
    switch(hashmap->ownership)
    {
        case Hashmap_Owned:
        {

            void* copykey = arena_list_alloc(&hashmap->arena, hashmap->key_size, hashmap->key_alignment, MINT_ALLOCATION_ZERO);
            DATASTRUCTURE_ASSERT(copykey != NULL, "Hashmap=%p failed to copy key (%u bytes)", hashmap->key_size);
            void* copyvalue = arena_list_alloc(&hashmap->arena, hashmap->value_size, hashmap->value_alignment, MINT_ALLOCATION_ZERO);
            DATASTRUCTURE_ASSERT(copyvalue != NULL, "Hashmap=%p failed to copy value (%u bytes)", hashmap->value_size);

            memcpy(copykey, key, hashmap->key_size); 
            memcpy(copyvalue, value, hashmap->value_size);

            *out = (Entry){
                .hash = hashmap->hash(key),
                .key = copykey,
                .value = copyvalue,
                .probe = 0,
                .occupied = true
            };
            break;
        }
        case Hashmap_Referenced:
            *out = (Entry){
                .hash = hashmap->hash(key),
                .key = key,
                .value = value,
                .probe = 0,
                .occupied = true
            };
            break;
    }
    return true;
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

        if (entry.hash == cur->hash)
        {
            b8 same = false;
            if (hashmap->equals)
            {
                same = hashmap->equals(entry.key, cur->key);
            }
            else
            {
                same = memcmp(entry.key, cur->key, hashmap->key_size) == 0;
            }
            if (same)
            {
                if (out != NULL)
                {
                    *((void**)out) = cur->value;
                }

                cur->value = entry.value;
                break;
            }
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
    DATASTRUCTURE_ASSERT(hashmap != NULL && key != NULL && value != NULL, "hashmap_put failed hashmap=%p key=%p value=%p", hashmap, key, value);
    if (hashmap->length >= hashmap->capacity * HASHMAP_LOAD)
    {
        u64 old_capacity = hashmap->capacity;
        u64 new_capacity = old_capacity << 1;

        Entry* old_entries = hashmap->entries;
        Entry* new_entries = (Entry*)(freelist_alloc(hashmap->heap, entry_size * new_capacity, entry_alignment, MINT_ALLOCATION_ZERO));
        DATASTRUCTURE_ASSERT(new_entries != NULL, "hashmap=%p failed to grow old_capacity=%u new_capacity=%u", hashmap, old_capacity, new_capacity);

        hashmap->capacity = new_capacity;
        hashmap->entries = new_entries;
        hashmap->length = 0;
        for (u64 i = 0; i < old_capacity; i++)
        {
            Entry entry = old_entries[i];
            if (entry.occupied)
            {
                entry.probe = 0;
                hashmap_insert(hashmap, entry, NULL);
            }
        }

        freelist_free(hashmap->heap, (b8*)old_entries);
        DATASTRUCTURE_TRACE(
            "hashmap=%p grew old_capacity=%u new_capacity=%u during put entries reallocated %p -> %p",
            hashmap, old_capacity, hashmap->capacity, old_entries, hashmap->entries
        );
    }

    Entry entry;
    if (!create_entry(hashmap, key, value, &entry))
    {
        return;
    }

    hashmap_insert(hashmap, entry, out);
}

void* hashmap_get(Hashmap* hashmap, void* key)
{
    DATASTRUCTURE_ASSERT(hashmap != NULL && key != NULL, "hashmap_get failed (NULL parameter): hashmap=%p key=%p", hashmap, key);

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


        if (cur->hash == hash)
        {
            b8 same = false;
            if (hashmap->equals)
            {
                same = hashmap->equals(key, cur->key);
            }
            else
            {
                same = memcmp(key, cur->key, hashmap->key_size) == 0;
            }

            if (same)
            {
                return cur->value;
            }
        }

        idx = (idx + 1) & (hashmap->capacity - 1);
        probe++;
    } while (idx != start); 

    return NULL;
}

void hashmap_remove(Hashmap* hashmap, void *key, void *out)
{
    DATASTRUCTURE_ASSERT(hashmap != NULL && key != NULL, "hashmap_remove failed (NULL parameter): hashmap=%p key=%p", hashmap, key);

    u64 hash = hashmap->hash(key);
    u64 idx = hash & (hashmap->capacity - 1);
    u64 start = idx;
    u64 probe = 0;

    while (true)
    {
        Entry* cur = &hashmap->entries[idx];

        if (!cur->occupied)
        {
            if (out != NULL)
            {
                *((void**)out) = NULL;
            }
            return;
        }

        if (cur->probe < probe)
        {
            if (out != NULL)
            {
                *((void**)out) = NULL;
            }
            return;
        }

        if (cur->hash == hash)
        {
            b8 same = false;
            if (hashmap->equals)
            {
                same = hashmap->equals(key, cur->key);
            }
            else
            {
                same = memcmp(key, cur->key, hashmap->key_size) == 0;
            }

            if (same)
            {
                break;
            }
        }

        idx = (idx + 1) & (hashmap->capacity - 1);
        probe++;
        if (idx == start)
        {
            if (out != NULL)
            {
                *((void**)out) = NULL;
            }
            return;
        }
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
        DATASTRUCTURE_WARNING("hashmap_clear called with NULL hashmap");
        return;
    }

    u64 cleared_length = hashmap->length;
    for (u64 i = 0; i < hashmap->capacity; i++)
    {
        hashmap->entries[i].occupied = false;
    }
    hashmap->length = 0;

    DATASTRUCTURE_TRACE(
        "hashmap=%p cleared %u entries (length now 0, capacity %u%c)",
        hashmap, cleared_length, hashmap->capacity,
        hashmap->ownership == Hashmap_Owned ? ", owned arena retained" : ""
    );
}

b8 hashmap_contains_key(Hashmap* hashmap, void* key)
{
    DATASTRUCTURE_ASSERT(hashmap != NULL && key != NULL, "hashmap_contains_key failed (NULL parameter): hashmap=%p key=%p", hashmap, key);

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

        if (cur->hash == hash)
        {
            b8 same = false;
            if (hashmap->equals)
            {
                same = hashmap->equals(key, cur->key);
            }
            else
            {
                same = memcmp(key, cur->key, hashmap->key_size) == 0;
            }

            if (same)
            {
                return true;
            }
        }

        probe++;
        idx = (idx + 1) & (hashmap->capacity - 1);
    }

    return false;
}

b8 hashmap_contains_value(Hashmap* hashmap, void* value)
{
    DATASTRUCTURE_ASSERT(hashmap != NULL && value != NULL, "hashmap_contains_key failed (NULL parameter): hashmap=%p value=%p", hashmap, value);

    for (u64 i = 0; i < hashmap->capacity; i++)
    {
        if (hashmap->entries[i].occupied && hashmap->entries[i].value == value)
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
        DATASTRUCTURE_WARNING("hashmap_empty called with NULL hashmap");
        return true;
    }
    return hashmap->length == 0;
}

Hashmap_Iterator hashmap_iterator(Hashmap* hashmap)
{
    if (hashmap == NULL)
    {
        DATASTRUCTURE_WARNING("hashmap_iterator called with NULL hashmap");
        return (Hashmap_Iterator){0};
    }

    return (Hashmap_Iterator){ .hashmap = hashmap, .cur = 0 };
}

Key_Value hashmap_next(Hashmap_Iterator* iterator)
{
    void* out = NULL;
    if (iterator == NULL)
    {
        DATASTRUCTURE_WARNING("hashmap_next called with NULL iterator");
        return (Key_Value){0};
    }

    Hashmap* hashmap = iterator->hashmap;
    while (out == NULL && iterator->cur != hashmap->capacity)
    {
        out = hashmap->entries[iterator->cur++].value;
    }

    return (Key_Value){ .key=hashmap->entries[iterator->cur - 1].key, .value=out };
}
