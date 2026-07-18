#include"mint_test.h"
#include"data_structures/array.h"
#include"data_structures/hashmap.h"
#include"data_structures/string.h"
#include"core/hash.h"
#include<string.h>

static void test_array_value(void)
{
    Array* arr = arr_create(u64, Array_Value);
    DATASTRUCTURE_ASSERT(arr != NULL, "arr_create failed");
    DATASTRUCTURE_ASSERT(arr->length == 0, "new array length");

    u64 v0 = 10;
    u64 v1 = 20;
    u64 v2 = 30;
    array_push(arr, &v0);
    array_push(arr, &v1);
    array_push(arr, &v2);
    DATASTRUCTURE_ASSERT(arr->length == 3, "array length after push");

    u64* g0 = (u64*)array_get(arr, 0);
    u64* g2 = (u64*)array_get(arr, 2);
    DATASTRUCTURE_ASSERT(g0 != NULL && *g0 == 10, "array_get 0");
    DATASTRUCTURE_ASSERT(g2 != NULL && *g2 == 30, "array_get 2");
    DATASTRUCTURE_ASSERT(*(u64*)array_front(arr) == 10, "array_front");
    DATASTRUCTURE_ASSERT(*(u64*)array_back(arr) == 30, "array_back");

    u64 out = 0;
    DATASTRUCTURE_ASSERT(array_pop(arr, &out) == true, "array_pop");
    DATASTRUCTURE_ASSERT(out == 30 && arr->length == 2, "array_pop value");

    array_clear(arr);
    DATASTRUCTURE_ASSERT(arr->length == 0, "array_clear");
    array_destroy(arr);
}

static void test_array_reference(void)
{
    Array* arr = arr_create(void*, Array_Reference);
    DATASTRUCTURE_ASSERT(arr != NULL, "ref arr_create failed");

    u64 a = 1;
    u64 b = 2;
    array_push(arr, &a);
    array_push(arr, &b);
    DATASTRUCTURE_ASSERT(arr->length == 2, "ref length");

    u64* got = (u64*)array_get(arr, 0);
    DATASTRUCTURE_ASSERT(got == &a && *got == 1, "ref get");

    array_destroy(arr);
}

static u64 test_hash_u64(void* key)
{
    return *(u64*)key;
}

static b8 test_eq_u64(void* a, void* b)
{
    return *(u64*)a == *(u64*)b;
}

static void test_hashmap(void)
{
    Hashmap map = hmap_create(u64, u64, Hashmap_Owned, test_hash_u64, test_eq_u64);
    DATASTRUCTURE_ASSERT(hashmap_empty(&map) == true, "new map empty");

    u64 k1 = 1;
    u64 v1 = 100;
    u64 k2 = 2;
    u64 v2 = 200;
    hashmap_put(&map, &k1, &v1, NULL);
    hashmap_put(&map, &k2, &v2, NULL);
    DATASTRUCTURE_ASSERT(map.length == 2, "map length");
    DATASTRUCTURE_ASSERT(hashmap_contains_key(&map, &k1) == true, "contains k1");

    u64* got = (u64*)hashmap_get(&map, &k1);
    DATASTRUCTURE_ASSERT(got != NULL && *got == 100, "hashmap_get");

    u64* removed = NULL;
    hashmap_remove(&map, &k1, &removed);
    DATASTRUCTURE_ASSERT(removed != NULL && *removed == 100, "hashmap_remove out");
    DATASTRUCTURE_ASSERT(hashmap_get(&map, &k1) == NULL, "removed key gone");

    hashmap_clear(&map);
    DATASTRUCTURE_ASSERT(hashmap_empty(&map) == true, "hashmap_clear");
    hashmap_destroy(&map);
}

static void test_string(void)
{
    String s = string_create("Hello");
    DATASTRUCTURE_ASSERT(s.chars != NULL, "string_create");
    DATASTRUCTURE_ASSERT(s.length == 5, "string length");

    string_concat(&s, " World");
    DATASTRUCTURE_ASSERT(strcmp(s.chars, "Hello World") == 0, "string_concat");

    DATASTRUCTURE_ASSERT(string_begins_with(&s, "Hello") == true, "begins_with");
    DATASTRUCTURE_ASSERT(string_ends_with(&s, "World") == true, "ends_with");
    DATASTRUCTURE_ASSERT(string_indexof(&s, "World") == 6, "indexof");

    String_View view = string_view_from_cstr("abc");
    DATASTRUCTURE_ASSERT(string_view_equals(view, string_view_from_cstr("abc")) == true, "view equals");

    String_View* interned = string_intern("intern-me");
    DATASTRUCTURE_ASSERT(interned != NULL, "string_intern");
    String_View* again = string_intern("intern-me");
    DATASTRUCTURE_ASSERT(interned == again, "string_intern stable");

    string_destroy(&s);
}

int main(void)
{
    mint_test_boot_memory();

    test_array_value();
    test_array_reference();
    test_hashmap();
    test_string();

    ENGINE_INFO("test_containers: ok");
    mint_test_shutdown_memory();
    return 0;
}
