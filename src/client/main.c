#include"core/time.h"
#include"core/file.h"
#include"core/logger.h"
#include"core/memory_context.h"
#include"data_structures/array.h"
#include"data_structures/hashmap.h"

// Main function meant for testing. Main should be client defined.
int main()
{
    mint_logger_init();
    mint_time_init();
    mint_memory_context_init();


    mint_memory_context_shutdown();
    mint_logger_shutdown();
    return 0;
}
