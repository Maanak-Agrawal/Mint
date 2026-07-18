#include"mint_test.h"
#include"allocators/arena.h"
#include"allocators/freelist.h"
#include"allocators/arena_list.h"
#include"allocators/generic_allocator.h"
#include"platform/virtual_memory.h"
#include"core/memory.h"

static void test_arena(void)
{
    Arena* arena = arena_create(MB(4), vm_page_size());
    MEMORY_ASSERT(arena != NULL, "arena_create failed");

    u64* a = arallocate(arena, u64, MINT_ALLOCATION_ZERO);
    MEMORY_ASSERT(a != NULL, "arena alloc a failed");
    MEMORY_ASSERT(*a == 0, "zero flag failed");
    *a = 42;

    u64 mark = arena->pos;
    u64* b = arallocate(arena, u64, MINT_ALLOCATION_NONE);
    MEMORY_ASSERT(b != NULL, "arena alloc b failed");
    *b = 7;
    MEMORY_ASSERT(a != b, "arena allocations must not alias");
    MEMORY_ASSERT(*a == 42, "earlier alloc corrupted");

    arena_popto(arena, mark);
    MEMORY_ASSERT(arena->pos == mark, "arena_popto did not restore mark");

    u64* c = arallocate_n(arena, u64, 8, MINT_ALLOCATION_ZERO);
    MEMORY_ASSERT(c != NULL, "arallocate_n failed");
    for (u64 i = 0; i < 8; i++)
    {
        MEMORY_ASSERT(c[i] == 0, "arallocate_n zero failed at %u", i);
    }

    arena_clear(arena);
    MEMORY_ASSERT(arena->pos == ARENA_BASE_POS, "arena_clear did not reset pos");

    // Grow past the initial commit window (exposes A-1 style commit bugs).
    u64 page = vm_page_size();
    u8* big = arena_alloc(arena, page * 3, alignof(u8), MINT_ALLOCATION_NONE);
    MEMORY_ASSERT(big != NULL, "arena multi-page alloc failed");
    big[0] = 1;
    big[page * 3 - 1] = 2;

    arena_destroy(arena);
}

static void test_freelist(void)
{
    Freelist* heap = freelist_create(MB(8), vm_page_size());
    MEMORY_ASSERT(heap != NULL, "freelist_create failed");

    u64* a = flallocate(heap, u64, MINT_ALLOCATION_ZERO);
    MEMORY_ASSERT(a != NULL, "flallocate a failed");
    *a = 11;

    u64* b = flallocate_n(heap, u64, 4, MINT_ALLOCATION_NONE);
    MEMORY_ASSERT(b != NULL, "flallocate_n failed");
    b[0] = 1;
    b[3] = 4;

    freelist_free(heap, (b8*)a);

    u64* c = flallocate(heap, u64, MINT_ALLOCATION_NONE);
    MEMORY_ASSERT(c != NULL, "flallocate after free failed");
    *c = 99;

    u64* grown = flrealloc(heap, (u8*)b, u64, 4, 8, MINT_ALLOCATION_NONE);
    MEMORY_ASSERT(grown != NULL, "flrealloc failed");
    MEMORY_ASSERT(grown[0] == 1 && grown[3] == 4, "flrealloc lost data");

    freelist_free(heap, (b8*)c);
    freelist_free(heap, (b8*)grown);
    freelist_reset(heap);
    freelist_destroy(heap);
}

static void test_arena_list(void)
{
    Arena_List list = arena_list_create(MB(1), vm_page_size());
    MEMORY_ASSERT(list.head != NULL, "arena_list_create failed");

    u64* a = (u64*)arlallocate(&list, u64, MINT_ALLOCATION_ZERO);
    MEMORY_ASSERT(a != NULL, "arlallocate failed");
    *a = 5;

    u64* many = (u64*)arlallocate_n(&list, u64, 16, MINT_ALLOCATION_NONE);
    MEMORY_ASSERT(many != NULL, "arlallocate_n failed");
    many[0] = 1;
    many[15] = 15;

    arena_list_clear(&list);
    arena_list_destroy(&list);
}

static void test_generic_allocator(void)
{
    Arena* arena = arena_create(MB(2), vm_page_size());
    MEMORY_ASSERT(arena != NULL, "arena_create for generic failed");

    Generic_Allocator ga = {
        .ctx = arena,
        .alloc = arena_generic_alloc,
        .free = NULL,
        .realloc = NULL
    };

    u32* p = allocate(&ga, u32, MINT_ALLOCATION_ZERO);
    MEMORY_ASSERT(p != NULL, "generic allocate failed");
    MEMORY_ASSERT(*p == 0, "generic zero failed");
    *p = 123;

    u32* n = allocate_n(&ga, u32, 3, MINT_ALLOCATION_NONE);
    MEMORY_ASSERT(n != NULL, "generic allocate_n failed");

    arena_destroy(arena);
}

int main(void)
{
    mint_test_boot();

    test_arena();
    test_freelist();
    test_arena_list();
    test_generic_allocator();

    ENGINE_INFO("test_allocators: ok");
    mint_test_shutdown();
    return 0;
}
