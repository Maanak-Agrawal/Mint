#pragma once
/*
 *  Homemade unit-test helpers for Mint.
 *  Checks use ENGINE_ASSERT / MEMORY_ASSERT / DATASTRUCTURE_ASSERT (log + abort).
 *  Run from repo root (CTest WORKING_DIRECTORY) so data/logs and fixtures resolve.
 */
#include"core/logger.h"
#include"core/memory_context.h"
#include"platform/time.h"
#include"core/types.h"
#include<stdio.h>
#include<string.h>
#include<sys/stat.h>
#include<errno.h>

#ifndef MINT_TEST_TEMP_DIR
#define MINT_TEST_TEMP_DIR "data/test"
#endif

static inline void mint_test_boot(void)
{
    mint_logger_bootload();
    mint_logger_init("log.json");
    mint_time_init();
}

static inline void mint_test_shutdown(void)
{
    mint_logger_shutdown();
}

static inline void mint_test_boot_memory(void)
{
    mint_test_boot();
    mint_memory_context_init();
}

static inline void mint_test_shutdown_memory(void)
{
    mint_memory_context_shutdown();
    mint_test_shutdown();
}

static inline void mint_test_ensure_temp_dir(void)
{
    // I dont want to write unit tests, this is all ai generated. I will have ai fix these whenever i get the chance (and feel like it)
    /*
    if (mkdir(MINT_TEST_TEMP_DIR, 0755) != 0 && errno != EEXIST)
    {
        ENGINE_ERROR("mint_test_ensure_temp_dir: mkdir failed for %c", MINT_TEST_TEMP_DIR);
    }
    */
}

static inline void mint_test_temp_path(char* out, u64 out_size, const char* name)
{
    ENGINE_ASSERT(out != NULL && out_size > 0, "mint_test_temp_path: bad buffer");
    ENGINE_ASSERT(name != NULL && name[0] != '\0', "mint_test_temp_path: bad name");
    int n = snprintf(out, (size_t)out_size, "%s/%s", MINT_TEST_TEMP_DIR, name);
    ENGINE_ASSERT(n > 0 && (u64)n < out_size, "mint_test_temp_path: path truncated");
}
