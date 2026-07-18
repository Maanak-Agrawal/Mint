#pragma once
#include"core/types.h"
#include"allocators/arena.h"

/*
 *  Chain link: owns one Arena*. Nodes themselves are allocated
 *  inside their arena (head node at NODE_POS / sizeof(Node)).
 */
typedef struct Node
{
    Arena* arena;
    struct Node* next;
} Node;

/*
 *  Chained bump allocators (value type — embed or return by value).
 *  `cur` is the active node for alloc; growth doubles the last arena's
 *  reserve and appends a new node.
 */
typedef struct 
{
    u64 initial_reserve;
    u64 commit_size;

    Node* head;
    Node* cur;
} Arena_List;

/*
 *  Typed size/alignment wrappers around arena_list_alloc (return u8*).
 */
#define arlallocate(arena_list, T, flags) (arena_list_alloc((arena_list), sizeof(T), alignof(T), (flags)))
#define arlallocate_n(arena_list, T, n, flags) (arena_list_alloc((arena_list), sizeof(T) * (n), alignof(T), (flags)))

/*
 *  Creates a list with one arena. On failure returns a zeroed /
 *  uninitialized list (head/cur NULL) — check before use.
 */
Arena_List arena_list_create(u64 initial_reserve, u64 commit_size);

/*
 *  Destroys every arena in the chain. Does not free Arena_List itself
 *  (value type). NULL-safe.
 */
void arena_list_destroy(Arena_List* arena_list);

/*
 *  Allocates from `cur` (advancing/growing the chain as needed).
 *  Returns NULL if the list is uninitialized or growth fails.
 */
u8* arena_list_alloc(Arena_List* arena_list, u64 size, u64 alignment, Mint_Allocation_Flags flags);

/*
 *  Finds the arena containing `ptr` and popto that offset; sets `cur`
 *  to that node. No-op if ptr is NULL or not found. Does not clear
 *  subsequent arenas.
 */
void arena_list_pop(Arena_List* arena_list, u8* ptr);

/*
 *  Like pop for the arena containing `ptr`, then resets every later
 *  arena to sizeof(Node) (retains node headers). Sets `cur` to the
 *  target node.
 */
void arena_list_popto(Arena_List* arena_list, u8* ptr);

/*
 *  Resets every arena to sizeof(Node) and sets `cur = head`.
 *  Live user pointers become invalid; chain structure is kept.
 */
void arena_list_clear(Arena_List* arena_list);
