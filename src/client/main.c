//#include"core/time.h"
//#include"core/file.h"
//#include"core/logger.h"
//#include"core/memory_context.h"
//#include "data_structures/array.h"
//
//// Main function meant for testing. Main should be client defined.
//int main()
//{
//    mint_logger_init();
//    mint_time_init();
//    mint_memory_context_init();
//
//
//    mint_memory_context_shutdown();
//    mint_logger_shutdown();
//    return 0;
//}
#include "core/time.h"
#include "core/file.h"
#include "core/logger.h"
#include "core/memory_context.h"
#include "core/virtual_memory.h"
#include "data_structures/array.h"

int main()
{
    mint_logger_init();
    mint_time_init();
    mint_memory_context_init();

    Array* array = array_create(
        sizeof(i32),
        alignof(i32),
        2,
        Array_Value,
        memory_context.persistent_heap
    );

    i32 a = 10;
    i32 b = 20;
    i32 c = 30;
    i32 d = 40;
    i32 e = 50;

    array_push(array, &a);
    array_push(array, &b);

    // Force a grow.
    array_push(array, &c);

    // Insert.
    array_insert(array, &d, 1);

    // Set.
    array_set(array, &e, 2);

    // Read back.
    for (u64 i = 0; i < 4; i++)
    {
        i32* value = array_get(array, i);
        if (value)
        {
            mint_log("array[%u] = %i", i, *value);
        }
    }

    mint_log("Front = %i", *(i32*)array_front(array));
    mint_log("Back  = %i", *(i32*)array_back(array));

    mint_log("Contains 50? %i", array_contains(array, &e));
    mint_log("Index of 50: %u", array_index_of(array, &e));

    i32 removed;

    array_remove(array, 1, &removed);
    mint_log("Removed %i", removed);

    array_swap_remove(array, 0, &removed);
    mint_log("Swap removed %i", removed);

    array_pop(array, &removed);
    mint_log("Popped %i", removed);

    array_reserve(array, 16);

    array_clear(array);

    array_destroy(array);

    mint_memory_context_shutdown();
    mint_logger_shutdown();
    return 0;
}
