#pragma once
#include "graphics/cpu_storage/thread_storage.h"
#include "platform/thread.h"

typedef struct
{
    Mint_Graphics_Thread_CPU_Storage** thread_storage;
    Mint_Mutex* lock;
} Mint_Graphics_CPU_Storage_Registry;

/*
Conceptually; this will work using a thread pool.
I dont really understand them at all, but we are essentially just creating
a bunch of reusable threads that will process jobs

For shutdown, we wait for them to finish up all jobs, and then we clean up the memory they had.
THis destroy method will assume that they are done.
*/


// ugliest 2 lines in the entire engine thus far...
Mint_Graphics_Thread_CPU_Storage_Registry mint_graphics_thread_cpu_storage_registry_create();
void mint_graphics_thread_cpu_storage_registry_destroy(Mint_Graphics_Thread_CPU_Storage_Registry* registry);
