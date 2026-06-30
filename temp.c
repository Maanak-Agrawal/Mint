/*
 * Standalone freelist allocator prototype for Mint.
 *
 * Build (macOS/Linux):
 *   cc -std=c17 -Wall -Wextra -o temp temp.c
 *   ./temp
 */

#include <stdalign.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

typedef uint64_t u64;
typedef uint32_t u32;
typedef uint8_t u8;
typedef u8 b8;

#define false ((b8)0)
#define true ((b8)1)
#ifndef NULL
#define NULL ((void*)0)
#endif

#define ALIGN_UP(n, a) (((u64)(n) + ((u64)(a) - 1)) & ~((u64)(a) - 1))
#define KB(x) ((u64)(x) * (1ull << 10))
#define MB(x) ((u64)(x) * (1ull << 20))

typedef enum {
    MINT_ALLOCATION_NONE = 0,
    MINT_ALLOCATION_ZERO = 1 << 0,
} Mint_Allocation_Flags;

typedef struct {
    void* data;
    u64 size;
} VM_Block;

typedef struct Free_Node Free_Node;

struct Free_Node {
    u64 block_size;
    Free_Node* next;
};

typedef struct {
    u64 block_size;
    u64 user_offset;
} Block_Meta;

typedef struct Freelist Freelist;

struct Freelist {
    u64 reserved;
    u64 commit_size;
    u64 bump_pos;
    u64 commit_pos;
    Free_Node* free_list;
};

#define FREELIST_ALIGN (sizeof(void*))
#define FREELIST_BASE_POS (sizeof(Freelist))
#define META_SIZE (sizeof(Block_Meta))
#define MIN_BLOCK_SIZE (sizeof(Free_Node))

static u64 vm_page_size(void)
{
    return (u64)getpagesize();
}

static VM_Block vm_reserve(u64 size)
{
    VM_Block block = {0};
    void* data = mmap(
        NULL,
        size,
        PROT_NONE,
        MAP_PRIVATE | MAP_ANON,
        -1,
        0
    );
    block.size = size;
    block.data = data;
    return block;
}

static b8 vm_commit(void* ptr, u64 size)
{
    return mprotect(ptr, size, PROT_READ | PROT_WRITE) == 0;
}

static void vm_release(void* ptr, u64 size)
{
    munmap(ptr, size);
}

static u64 freelist_user_offset(u64 alignment)
{
    return ALIGN_UP(MIN_BLOCK_SIZE + META_SIZE, alignment);
}

static u64 freelist_block_size_for(u64 size, u64 alignment)
{
    u64 user_offset = freelist_user_offset(alignment);
    u64 block_size = user_offset + size;
    if (block_size < MIN_BLOCK_SIZE) {
        block_size = MIN_BLOCK_SIZE;
    }
    if (block_size < user_offset) {
        return 0;
    }
    return block_size;
}

static void freelist_write_meta(u8* block, u64 block_size, u64 user_offset)
{
    Block_Meta* meta = (Block_Meta*)(block + user_offset - META_SIZE);
    meta->block_size = block_size;
    meta->user_offset = user_offset;
}

static b8 freelist_ensure_committed(Freelist* freelist, u64 need_end)
{
    if (need_end <= freelist->commit_pos) {
        return true;
    }

    u64 new_commit_pos = ALIGN_UP(need_end, freelist->commit_size);
    if (new_commit_pos > freelist->reserved) {
        return false;
    }

    u8* base = (u8*)freelist;
    u64 commit_delta = new_commit_pos - freelist->commit_pos;
    if (!vm_commit(base + freelist->commit_pos, commit_delta)) {
        return false;
    }

    freelist->commit_pos = new_commit_pos;
    return true;
}

static u8* freelist_bump_alloc(Freelist* freelist, u64 block_size)
{
    u64 block_start = freelist->bump_pos;
    u64 block_end = block_start + block_size;

    if (block_end > freelist->reserved) {
        return NULL;
    }

    if (!freelist_ensure_committed(freelist, block_end)) {
        return NULL;
    }

    freelist->bump_pos = block_end;
    return (u8*)freelist + block_start;
}

static void freelist_push_free(Freelist* freelist, u8* block, u64 block_size)
{
    Free_Node* node = (Free_Node*)block;
    node->block_size = block_size;
    node->next = freelist->free_list;
    freelist->free_list = node;
}

static u8* freelist_take_from_free_list(Freelist* freelist, u64 size, u64 block_size, u64 user_offset,
                                        Mint_Allocation_Flags flags)
{
    Free_Node** prev = &freelist->free_list;
    for (Free_Node* node = freelist->free_list; node != NULL; node = node->next) {
        if (node->block_size >= block_size) {
            u64 remainder = node->block_size - block_size;
            u8* block = (u8*)node;

            if (remainder >= MIN_BLOCK_SIZE) {
                u8* split = block + block_size;
                freelist_push_free(freelist, split, remainder);
            }

            *prev = node->next;

            freelist_write_meta(block, block_size, user_offset);
            u8* user = block + user_offset;
            if (flags & MINT_ALLOCATION_ZERO) {
                memset(user, 0, size);
            }
            return user;
        }
        prev = &node->next;
    }

    return NULL;
}

Freelist* freelist_create(u64 reserve_size, u64 commit_size)
{
    reserve_size = ALIGN_UP(reserve_size, FREELIST_ALIGN);
    commit_size = ALIGN_UP(commit_size, FREELIST_ALIGN);
    if (commit_size == 0 || reserve_size < FREELIST_BASE_POS + MIN_BLOCK_SIZE) {
        return NULL;
    }

    VM_Block block = vm_reserve(reserve_size);
    if (block.data == MAP_FAILED) {
        return NULL;
    }

    Freelist* freelist = (Freelist*)block.data;
    if (!vm_commit(freelist, commit_size)) {
        vm_release(freelist, reserve_size);
        return NULL;
    }

    freelist->reserved = reserve_size;
    freelist->commit_size = commit_size;
    freelist->bump_pos = FREELIST_BASE_POS;
    freelist->commit_pos = commit_size;
    freelist->free_list = NULL;
    return freelist;
}

void freelist_destroy(Freelist* freelist)
{
    if (freelist == NULL) {
        return;
    }
    vm_release(freelist, freelist->reserved);
}

u8* freelist_alloc(Freelist* freelist, u64 size, u64 alignment, Mint_Allocation_Flags flags)
{
    if (freelist == NULL || size == 0) {
        return NULL;
    }
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        return NULL;
    }

    u64 user_offset = freelist_user_offset(alignment);
    u64 block_size = freelist_block_size_for(size, alignment);
    if (block_size == 0) {
        return NULL;
    }

    u8* user = freelist_take_from_free_list(freelist, size, block_size, user_offset, flags);
    if (user != NULL) {
        return user;
    }

    u8* block = freelist_bump_alloc(freelist, block_size);
    if (block == NULL) {
        return NULL;
    }

    freelist_write_meta(block, block_size, user_offset);
    user = block + user_offset;
    if (flags & MINT_ALLOCATION_ZERO) {
        memset(user, 0, size);
    }
    return user;
}

void freelist_free(Freelist* freelist, b8* mem)
{
    if (freelist == NULL || mem == NULL) {
        return;
    }

    Block_Meta* meta = (Block_Meta*)((u8*)mem - META_SIZE);
    u8* block = (u8*)mem - meta->user_offset;
    freelist_push_free(freelist, block, meta->block_size);
}

void freelist_clear(Freelist* freelist, b8* mem)
{
    if (freelist == NULL) {
        return;
    }

    if (mem != NULL) {
        Block_Meta* meta = (Block_Meta*)((u8*)mem - META_SIZE);
        memset(mem, 0, meta->block_size - meta->user_offset);
        return;
    }

    freelist->bump_pos = FREELIST_BASE_POS;
    freelist->free_list = NULL;
}

static void freelist_demo(void)
{
    Freelist* fl = freelist_create(MB(4), vm_page_size());
    if (fl == NULL) {
        fprintf(stderr, "freelist_create failed\n");
        return;
    }

    u8* a = freelist_alloc(fl, 64, alignof(u64), MINT_ALLOCATION_ZERO);
    u8* b = freelist_alloc(fl, 128, alignof(u64), MINT_ALLOCATION_NONE);
    u8* c = freelist_alloc(fl, 32, 16, MINT_ALLOCATION_ZERO);

    if (a == NULL || b == NULL || c == NULL) {
        fprintf(stderr, "freelist_alloc failed\n");
        freelist_destroy(fl);
        return;
    }

    a[0] = 0xAA;
    b[0] = 0xBB;
    c[0] = 0xCC;

    freelist_free(fl, a);
    freelist_free(fl, b);

    u8* reused = freelist_alloc(fl, 48, alignof(u64), MINT_ALLOCATION_NONE);
    if (reused == NULL) {
        fprintf(stderr, "freelist reuse alloc failed\n");
        freelist_destroy(fl);
        return;
    }

    printf("freelist demo ok (reused=%p c=%p)\n", (void*)reused, (void*)c);

    freelist_clear(fl, NULL);
    freelist_destroy(fl);
}

int main(void)
{
    freelist_demo();
    return 0;
}
