#include "platform/thread.h"
#include "graphics/cpu_storage/thread_storage.h"

struct Mint_Graphics_CPU_Storage_Registry
{
    Mint_Graphics_Thread_CPU_Storage** thread_storage;
    Mint_Mutex lock;
};
