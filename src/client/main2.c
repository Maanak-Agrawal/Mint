#include "allocators/freelist.h"
#include "core/virtual_memory.h"
#include "data_structures/hashmap.h"
#include "core/time.h"
#include "core/file.h"
#include "core/logger.h"
#include "core/memory_context.h"

typedef struct
{
    int id;
    float x;
} TestValue;

static u64 hash_int(void* key)
{
    return (u64)(*(int*)key);
}

static b8 equals_int(void* a, void* b)
{
    return *(int*)a == *(int*)b;
}

int main()
{
    mint_logger_init();
    mint_time_init();
    mint_memory_context_init();

    Freelist* freelist = freelist_create(GB(1), vm_page_size());

    Hashmap map = hashmap_create(
        freelist,
        sizeof(int),
        alignof(int),
        sizeof(TestValue),
        alignof(TestValue),
        hash_int,
        equals_int
    );

    // -------------------------
    // INSERT TESTS
    // -------------------------
    int keys[5] = {1, 2, 3, 4, 5};

    for (int i = 0; i < 5; i++)
    {
        TestValue v = {
            .id = i,
            .x = i * 10.0f
        };

        hashmap_put(&map, &keys[i], &v, NULL);
    }

    // -------------------------
    // LOOKUP TESTS
    // -------------------------
    for (int i = 0; i < 5; i++)
    {
        TestValue* v = (TestValue*)hashmap_get(&map, &keys[i]);

        if (v)
        {
            mint_log("GET key=%d -> id=%d x=%f", keys[i], v->id, v->x);
        }
        else
        {
            mint_log("GET FAILED key=%d", keys[i]);
        }
    }

    // -------------------------
    // OVERWRITE TEST
    // -------------------------
    {
        TestValue v = {.id = 999, .x = 1234.0f};
        hashmap_put(&map, &keys[2], &v, NULL);

        TestValue* check = (TestValue*)hashmap_get(&map, &keys[2]);
        mint_log("OVERWRITE key=3 -> id=%d x=%f", check->id, check->x);
    }

    // -------------------------
    // CONTAINS TESTS
    // -------------------------
    for (int i = 0; i < 5; i++)
    {
        b8 has = hashmap_contains_key(&map, &keys[i]);
        mint_log("CONTAINS key=%d -> %d", keys[i], has);
    }

    // -------------------------
    // REMOVE TEST
    // -------------------------
    hashmap_remove(&map, &keys[1], NULL);
    mint_log("Removed key=2");

    b8 still_there = hashmap_contains_key(&map, &keys[1]);
    mint_log("Contains key=2 after remove -> %d", still_there);

    // -------------------------
    // CLEAR TEST
    // -------------------------
    hashmap_clear(&map);
    mint_log("Cleared hashmap");

    for (int i = 0; i < 5; i++)
    {
        b8 has = hashmap_contains_key(&map, &keys[i]);
        mint_log("POST-CLEAR key=%d -> %d", keys[i], has);
    }

    mint_memory_context_shutdown();
    mint_logger_shutdown();
    return 0;
}
