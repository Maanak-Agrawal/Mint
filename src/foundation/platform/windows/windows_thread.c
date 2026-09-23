#include "platform/thread.h"
#include <windows.h>
#include <stdlib.h>
#include <assert.h>
#include <assert.h>

static_assert(sizeof(CRITICAL_SECTION)    <= sizeof(Mint_Mutex), "CRITICAL_SECTION too large for Mint_Mutex storage");
static_assert(sizeof(CONDITION_VARIABLE)  <= sizeof(Mint_Cond),  "CONDITION_VARIABLE too large for Mint_Cond storage");

struct Mint_Thread
{
    HANDLE handle;
};

typedef struct
{
    Mint_Thread_Fn fn;
    void* user_data;
} Thread_Launch_Data;

static DWORD WINAPI thread_trampoline(LPVOID arg)
{
    Thread_Launch_Data* data = (Thread_Launch_Data*)arg;
    Mint_Thread_Fn fn = data->fn;
    void* user_data = data->user_data;
    freelist_free(memory_context.persistent_heap, (u8*)data); // launch data is only needed to smuggle fn/user_data across the pthread_create boundary
    fn(user_data);
    return 0;
}

Mint_Thread* thread_create(Mint_Thread_Fn fn, void* user_data)
{
    Mint_Thread* t = (Mint_Thread*)freelist_alloc(memory_context.persistent_heap, sizeof(Mint_Thread), alignof(Mint_Thread), MINT_ALLOCATION_NONE);
    Thread_Launch_Data* data = (Thread_Launch_Data*)freelist_alloc(memory_context.persistent_heap, sizeof(Thread_Launch_Data), alignof(Thread_Launch_Data), MINT_ALLOCATION_NONE);
    data->fn = fn;
    data->user_data = user_data;

    t->handle = CreateThread(NULL, 0, thread_trampoline, data, 0, NULL);
    if (t->handle == NULL)
    {
        freelist_free(memory_context.persistent_heap, (u8*)data);
        freelist_free(memory_context.persistent_heap, (u8*)t);
        return NULL;
    }
    return t;
}

void thread_join(Mint_Thread* t)
{
    if (t == NULL) { return; }
    WaitForSingleObject(t->handle, INFINITE);
}

void thread_destroy(Mint_Thread* t)
{
    if (t == NULL) { return; }
    CloseHandle(t->handle); // the asymmetry vs. posix: Win32 handles must be explicitly closed
    freelist_free(memory_context.persistent_heap, (u8*)t);
}

void thread_sleep_ms(u64 ms) { Sleep((DWORD)ms); }
u64  thread_current_id(void) { return (u64)GetCurrentThreadId(); }

void mutex_init(Mint_Mutex* m)    { InitializeCriticalSection((CRITICAL_SECTION*)m->opaque); }
void mutex_lock(Mint_Mutex* m)    { EnterCriticalSection((CRITICAL_SECTION*)m->opaque); }
void mutex_unlock(Mint_Mutex* m)  { LeaveCriticalSection((CRITICAL_SECTION*)m->opaque); }
void mutex_destroy(Mint_Mutex* m) { DeleteCriticalSection((CRITICAL_SECTION*)m->opaque); }

void cond_init(Mint_Cond* c) { InitializeConditionVariable((CONDITION_VARIABLE*)c->opaque); }

void cond_wait(Mint_Cond* c, Mint_Mutex* m)
{
    SleepConditionVariableCS((CONDITION_VARIABLE*)c->opaque, (CRITICAL_SECTION*)m->opaque, INFINITE);
}

b8 cond_timedwait(Mint_Cond* c, Mint_Mutex* m, u64 timeout_ms)
{
    BOOL ok = SleepConditionVariableCS((CONDITION_VARIABLE*)c->opaque, (CRITICAL_SECTION*)m->opaque, (DWORD)timeout_ms);
    return (!ok && GetLastError() == ERROR_TIMEOUT);
}

void cond_signal(Mint_Cond* c)    { WakeConditionVariable((CONDITION_VARIABLE*)c->opaque); }
void cond_broadcast(Mint_Cond* c) { WakeAllConditionVariable((CONDITION_VARIABLE*)c->opaque); }
void cond_destroy(Mint_Cond* c)   { (void)c; } // Win32 CONDITION_VARIABLE has no destroy call — nothing to release