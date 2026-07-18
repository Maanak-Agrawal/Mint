#include"mint_test.h"
#include"core/hash.h"
#include"core/logger.h"
#include"core/memory_context.h"
#include<string.h>

static void test_hash(void)
{
    u64 h1 = hashcstr((void*)"mint");
    u64 h2 = hashcstr((void*)"mint");
    u64 h3 = hashcstr((void*)"Mint");
    ENGINE_ASSERT(h1 == h2, "hashcstr stable");
    ENGINE_ASSERT(h1 != h3, "hashcstr differs by case");

    ENGINE_ASSERT(equalscstr((void*)"abc", (void*)"abc") == true, "equalscstr equal");
    ENGINE_ASSERT(equalscstr((void*)"abc", (void*)"abd") == false, "equalscstr unequal");
}

static void test_logger_policy(void)
{
    /* Boot already happened in main. Exercise channel policy APIs. */
    mint_logger_set_level(MINT_LOG_ENGINE, MINT_LOG_ERROR);
    mint_logger_disable_channel(MINT_LOG_DATASTRUCTURE);
    mint_logger_enable_channel(MINT_LOG_DATASTRUCTURE);
    mint_logger_set_level(MINT_LOG_ENGINE, MINT_LOG_INFO);

    Mint_Log_Handle def = mint_log_default();
    ENGINE_ASSERT(def >= 0, "mint_log_default after boot");

    mint_log_set_limit(def, 100);
    ENGINE_INFO("logger policy exercised");
}

static void test_memory_context(void)
{
    mint_memory_context_init();
    ENGINE_ASSERT(memory_context.persistent_arena != NULL, "persistent_arena");
    ENGINE_ASSERT(memory_context.scratch_arena != NULL, "scratch_arena");
    ENGINE_ASSERT(memory_context.persistent_heap != NULL, "persistent_heap");
    ENGINE_ASSERT(memory_context.persistent_heap_generic.alloc != NULL, "heap generic");
    ENGINE_ASSERT(memory_context.persistent_arena_generic.alloc != NULL, "arena generic");
    mint_memory_context_shutdown();
}

int main(void)
{
    mint_test_boot();

    test_hash();
    test_logger_policy();
    test_memory_context();

    ENGINE_INFO("test_core: ok");
    mint_test_shutdown();
    return 0;
}
