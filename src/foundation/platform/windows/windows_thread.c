#include "platform/thread.h"
#include "core/memory_context.h"
#include <windows.h>
#include <assert.h>

static_assert(sizeof(CRITICAL_SECTION)   <= sizeof(Mint_Mutex), "CRITICAL_SECTION too large for Mint_Mutex storage");
static_assert(sizeof(CONDITION_VARIABLE) <= sizeof(Mint_Cond),  "CONDITION_VARIABLE too large for Mint_Cond storage");

typedef struct
{
    HANDLE handle;
    b8 heap_allocated;
} Thread_Internal;

static_assert(sizeof(Thread_Internal) <= sizeof(Mint_Thread), "Thread_Internal too large for Mint_Thread storage");


u32 thread_get_logical_processor_count(void)
{
    SYSTEM_INFO info;
    GetSystemInfo(&info);

    return (u32)info.dwNumberOfProcessors;
}

static DWORD WINAPI thread_trampoline(LPVOID arg)
{
    Thread_Launch_Data* data = (Thread_Launch_Data*)arg;
    Mint_Thread_Fn fn = data->fn;
    void* user_data = data->user_data;
    if (data->heap_allocated)
    {
        freelist_free(memory_context.persistent_heap, (u8*)data); // launch data is only needed to smuggle fn/user_data across the CreateThread boundary
    }
    fn(user_data);
    return 0;
}

Mint_Thread* thread_create(Mint_Thread_Fn fn, void* user_data)
{
    Mint_Thread* t = (Mint_Thread*)freelist_alloc(memory_context.persistent_heap, sizeof(Mint_Thread), alignof(Mint_Thread), MINT_ALLOCATION_NONE);
    Thread_Launch_Data* data = (Thread_Launch_Data*)freelist_alloc(memory_context.persistent_heap, sizeof(Thread_Launch_Data), alignof(Thread_Launch_Data), MINT_ALLOCATION_NONE);
    data->fn = fn;
    data->user_data = user_data;
    data->heap_allocated = true;

    Thread_Internal* internal = (Thread_Internal*)(t);
    internal->heap_allocated = true;

    internal->handle = CreateThread(NULL, 0, thread_trampoline, data, 0, NULL);
    if (internal->handle == NULL)
    {
        freelist_free(memory_context.persistent_heap, (u8*)data);
        freelist_free(memory_context.persistent_heap, (u8*)t);
        return NULL;
    }

    return t;
}

void thread_create_into(Mint_Thread* out_thread, Thread_Launch_Data* out_launch, Mint_Thread_Fn fn, void* user_data)
{
    out_launch->fn = fn;
    out_launch->user_data = user_data;
    out_launch->heap_allocated = false;

    Thread_Internal* internal = (Thread_Internal*)(out_thread);
    internal->heap_allocated = false;

    internal->handle = CreateThread(NULL, 0, thread_trampoline, out_launch, 0, NULL);
}

void thread_join(Mint_Thread* t)
{
    if (t == NULL) { return; }
    WaitForSingleObject(((Thread_Internal*)(t))->handle, INFINITE);
}

void thread_destroy(Mint_Thread* t)
{
    if (t == NULL) { return; }
    Thread_Internal* internal = (Thread_Internal*)(t);
    CloseHandle(internal->handle); // Win32-specific: the handle itself always needs closing, heap-allocated or not
    if (internal->heap_allocated)
    {
        freelist_free(memory_context.persistent_heap, (u8*)t);
    }
}

void thread_sleep_ms(u64 ms) { Sleep((DWORD)ms); }
u64  thread_current_id(void) { return (u64)GetCurrentThreadId(); }

void mutex_init(Mint_Mutex* m)    { InitializeCriticalSection((CRITICAL_SECTION*)m); }
void mutex_lock(Mint_Mutex* m)    { EnterCriticalSection((CRITICAL_SECTION*)m); }
void mutex_unlock(Mint_Mutex* m)  { LeaveCriticalSection((CRITICAL_SECTION*)m); }
void mutex_destroy(Mint_Mutex* m) { DeleteCriticalSection((CRITICAL_SECTION*)m); }

void cond_init(Mint_Cond* c) { InitializeConditionVariable((CONDITION_VARIABLE*)c); }

void cond_wait(Mint_Cond* c, Mint_Mutex* m)
{
    SleepConditionVariableCS((CONDITION_VARIABLE*)c, (CRITICAL_SECTION*)m, INFINITE);
}

b8 cond_timedwait(Mint_Cond* c, Mint_Mutex* m, u64 timeout_ms)
{
    BOOL ok = SleepConditionVariableCS((CONDITION_VARIABLE*)c, (CRITICAL_SECTION*)m, (DWORD)timeout_ms);
    return (!ok && GetLastError() == ERROR_TIMEOUT);
}

void cond_signal(Mint_Cond* c)    { WakeConditionVariable((CONDITION_VARIABLE*)c); }
void cond_broadcast(Mint_Cond* c) { WakeAllConditionVariable((CONDITION_VARIABLE*)c); }
void cond_destroy(Mint_Cond* c)   { (void)c; } // Win32 CONDITION_VARIABLE has no destroy call
