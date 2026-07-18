#include"allocators/arena_list.h"
#include "allocators/arena.h"
#include"core/logger.h"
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
    if (head_arena == NULL)
    {
        MEMORY_ERROR("Arena_List create failed: arena_create returned NULL");
        return list;
    }

    list.cur = arallocate(head_arena, Node, MINT_ALLOCATION_NONE);
    if (list.cur == NULL)
    {
        MEMORY_ERROR("Arena_List create failed: could not allocate head node");
        arena_destroy(head_arena);
        return (Arena_List){0};
    }

    list.cur->arena = head_arena;
    list.cur->next = NULL;
    list.head = list.cur;

    MEMORY_TRACE(
        "Arena_List created\n"
        "\tInitial reserve: %u bytes\n"
        "\tCommit size: %u bytes\n"
        "\tHead node: %p\n"
        "\tHead arena: %p",
        initial_reserve, commit_size, list.head, head_arena
    );

    return list;
}

void arena_list_destroy(Arena_List *arena_list)
{
    if (arena_list == NULL)
    {
        return;
    }

    MEMORY_TRACE("Destroying Arena_List with head node %p", arena_list->head);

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
        MEMORY_WARNING("Arena_List alloc called with NULL list");
        return NULL;
    }

    if (arena_list->cur == NULL || arena_list->cur->arena == NULL)
    {
        MEMORY_ERROR("Arena_List alloc called with uninitialized list");
        return NULL;
    }

    MEMORY_TRACE(
        "Arena_List alloc %u bytes with alignment %u and flags %u\n"
        "\tCurrent node: %p\n"
        "\tCurrent arena: %p",
        size, alignment, flags, arena_list->cur, arena_list->cur->arena
    );

    u64 adjusted = ALIGN_UP(size, alignment);
    Node* cur_node = arena_list->cur;
    Arena* cur = cur_node->arena;
    while (cur->reserved - cur->pos < adjusted)
    {
        if (cur_node->next)
        {
            MEMORY_TRACE(
                "Arena_List advancing to next node %p (arena %p)",
                cur_node->next, cur_node->next->arena
            );
            cur_node = cur_node->next;
            cur = cur_node->arena;
            arena_list->cur = cur_node;
        }
        else
        {
            MEMORY_TRACE(
                "Arena_List growing: new arena reserve %u bytes, commit %u bytes",
                cur->reserved * 2, arena_list->commit_size
            );

            Arena* new = arena_create(cur->reserved * 2, arena_list->commit_size);
            if (new == NULL)
            {
                MEMORY_ERROR("Arena_List grow failed: arena_create returned NULL");
                return NULL;
            }

            Node* next = arallocate(new, Node, MINT_ALLOCATION_NONE);
            if (next == NULL)
            {
                MEMORY_ERROR("Arena_List grow failed: could not allocate node");
                arena_destroy(new);
                return NULL;
            }

            next->arena = new;
            next->next = NULL;

            cur_node->next = next;
            cur_node = next;
            arena_list->cur = next;
            cur = new;

            MEMORY_TRACE(
                "Arena_List added node %p with arena %p",
                next, new
            );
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

    MEMORY_TRACE("Arena_List pop to pointer %p", ptr);

    Node* cur = arena_list->head;
    while (cur != NULL)
    {
        Arena* arena = cur->arena;

        if (ptr >= (u8*)arena && ptr < (u8*)arena + arena->reserved)
        {
            arena_popto(arena, (u64)(ptr - (u8*)arena));
            arena_list->cur = cur;
            MEMORY_TRACE(
                "Arena_List pop found pointer in arena %p, current node set to %p",
                arena, cur
            );
            return;
        }

        cur = cur->next;
    }

    MEMORY_WARNING("Arena_List pop: pointer %p not found in any arena", ptr);
}

void arena_list_popto(Arena_List *arena_list, u8 *ptr)
{
    if (arena_list == NULL || ptr == NULL)
    {
        return;
    }

    MEMORY_TRACE("Arena_List popto pointer %p", ptr);

    Node* cur = arena_list->head;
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
                MEMORY_TRACE(
                    "Arena_List popto found pointer in arena %p, current node set to %p",
                    arena, cur
                );
            }
        }
        else
        {
            MEMORY_TRACE(
                "Arena_List popto clearing subsequent arena %p to node offset",
                arena
            );
            arena_popto(arena, NODE_POS);
        }

        cur = cur->next;
    }

    if (!found)
    {
        MEMORY_WARNING("Arena_List popto: pointer %p not found in any arena", ptr);
    }
}

void arena_list_clear(Arena_List *arena_list)
{
    if (arena_list == NULL)
    {
        return;
    }

    MEMORY_TRACE("Arena_List clear with head node %p", arena_list->head);

    if (arena_list->head == NULL)
    {
        return;
    }

    Node* cur = arena_list->head;
    do
    {
        arena_popto(cur->arena, NODE_POS);
        cur = cur->next;
    } while (cur != NULL);

    arena_list->cur = arena_list->head;
}

