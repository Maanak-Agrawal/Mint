#include"allocators/arena_list.h"
#include "allocators/arena.h"
#include"core/memory.h"

#define NODE_POS sizeof(Node)

Arena_List arena_list_create(u64 initial_reserve, u64 commit_size)
{
    Arena_List list = (Arena_List){
        .initial_reserve = initial_reserve,
        .commit_size = commit_size,
        .cur = NULL,
        .head = NULL
    };

    Arena* head_arena = arena_create(initial_reserve, commit_size);
    list.cur = arallocate(head_arena, Node, MINT_ALLOCATION_NONE); 
    list.cur->arena = head_arena;
    list.cur->next = NULL;
    list.head = list.cur;

    return list;
}

void arena_list_destroy(Arena_List *arena_list)
{
    if (arena_list == NULL)
    {
        return;
    }

    Node* cur = arena_list->head;
    while (cur)
    {
        Node* next = cur->next;
        arena_destroy(cur->arena);
        cur = next;
    }
}

u8* arena_list_alloc(Arena_List* arena_list, u64 size, u64 alignment, Mint_Allocation_Flags flags)
{
    if (arena_list == NULL)
    {
        return NULL;
    }

    u64 adjusted = ALIGN_UP(size, alignment);
    Node* cur_node = arena_list->cur;
    Arena* cur = cur_node->arena;
    while (cur->reserved - cur->pos < adjusted)
    {
        if (cur_node->next)
        {
            cur_node = cur_node->next;
        }
        else
        {
            Arena* new = arena_create(cur->reserved * 2, arena_list->commit_size);
            Node* next = arallocate(new, Node, MINT_ALLOCATION_NONE);
            next->arena = new;
            next->next = NULL;

            cur_node->next = next;
            cur_node = next;
            arena_list->cur = next;
            cur = new;
        }
    }

    return arena_alloc(cur, size, alignment, flags);
}

void arena_list_pop(Arena_List *arena_list, u8* ptr)
{
    if (arena_list == NULL || ptr == NULL)
    {
        return;
    }

    Node* cur = arena_list->head;
    while (cur != NULL)
    {
        Arena* arena = cur->arena;

        if (ptr >= (u8*)arena && ptr < (u8*)arena + arena->reserved)
        {
            arena_pop(arena, (u64)(ptr - (u8*)arena));
            arena_list->cur = cur;
            return;
        }

        cur = cur->next;
    }
}

void arena_list_popto(Arena_List *arena_list, u8 *ptr)
{
    if (arena_list == NULL || ptr == NULL)
    {
        return;
    }
    Node* cur = arena_list->head;
    Arena* arr = cur->arena;
    b8 found = false;

    while (cur != NULL)
    {
        Arena* arena = cur->arena;

        if (!found)
        {
            if (ptr >= (u8*)arena && ptr < (u8*)arena + arena->reserved)
            {
                arena_popto(arena, (u64)(ptr - (u8*)arena));
                arena_list->cur = cur;
                found = true;
            }
        }
        else
        {
            arena_popto(arena, NODE_POS); 
        }

        cur = cur->next;
    }
}

void arena_list_clear(Arena_List *arena_list)
{
    if (arena_list == NULL)
    {
        return;
    }

    Node* cur = arena_list->head;
    do
    {
        arena_popto(cur->arena,  NODE_POS);
        cur = cur->next;
    } while (cur != NULL);

    arena_list->cur = arena_list->head;
}

