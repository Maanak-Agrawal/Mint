#pragma once
#include"core/types.h"
#include"allocators/arena.h"

typedef struct Node
{
    Arena* arena;
    struct Node* next;
} Node;

typedef struct 
{
    const u64 initial_reserve;
    const u64 commit_size;

    Node* head;
    Node* cur;
} Arena_List;

#define arlallocate(arena_list, T, flags) (arena_list_alloc((arena_list), sizeof(T), alignof(T), (flags)))
#define arlallocate_n(arena_list, T, n, flags) (arena_list_alloc((arena_list), sizeof(T) * (n), alignof(T), (flags)))

Arena_List arena_list_create(u64 initial_reserve, u64 commit_size);

void arena_list_destroy(Arena_List* arena_list);

u8* arena_list_alloc(Arena_List* arena_list, u64 size, u64 alignment, Mint_Allocation_Flags flags);

void arena_list_pop(Arena_List* arena_list, u8* ptr);

void arena_list_popto(Arena_List* arena_list, u8* ptr);

void arena_list_clear(Arena_List* arena_list);

