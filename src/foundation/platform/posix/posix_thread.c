#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "core/logger.h"
#include "platform/thread.h"
#include "core/memory_context.h"
#include <pthread.h>
#include <time.h>
#include <errno.h>
#include <assert.h>
#include <unistd.h>
static_assert(sizeof(pthread_mutex_t) <= sizeof(Mint_Mutex), "pthread_mutex_t too large for Mint_Mutex storage");
static_assert(sizeof(pthread_cond_t)  <= sizeof(Mint_Cond),  "pthread_cond_t too large for Mint_Cond storage");

typedef struct
{
    pthread_t handle;
    b8 heap_allocated;
} Thread_Internal;

static_assert(sizeof(Thread_Internal) <= sizeof(Mint_Thread), "Thread_Internal too large for Mint_Thread storage");

u32 get_cpu_cores()
{
    long count = sysconf(_SC_NPROCESSORS_ONLN);

    return count > 0 ? (u32)count : 1;
}

static void* thread_trampoline(void* arg)
{
    Thread_Launch_Data* data = (Thread_Launch_Data*)arg;
    Mint_Thread_Fn fn = data->fn;
    void* user_data = data->user_data;
    if (data->heap_allocated)
    {
        freelist_free(memory_context.persistent_heap, (u8*)data); // launch data is only needed to smuggle fn/user_data across the pthread_create boundary
    }
    fn(user_data);
    return NULL;
}

Mint_Thread* thread_create(Mint_Thread_Fn fn, void* user_data)
{
    Mint_Thread* t = (Mint_Thread*)freelist_alloc(memory_context.persistent_heap, sizeof(Mint_Thread), alignof(Mint_Thread), MINT_ALLOCATION_NONE);
    Thread_Launch_Data* data = (Thread_Launch_Data*)freelist_alloc(memory_context.persistent_heap, sizeof(Thread_Launch_Data), alignof(Thread_Launch_Data), MINT_ALLOCATION_NONE);
    data->fn = fn;
    data->user_data = user_data;

    Thread_Internal* internal = (Thread_Internal*)(t);
    internal->heap_allocated = true;
    if (pthread_create(&internal->handle, NULL, thread_trampoline, data) != 0)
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
    Thread_Internal* internal = (Thread_Internal*)(out_thread);
    internal->heap_allocated = false;

    pthread_create(&internal->handle, NULL, thread_trampoline, out_launch) == 0;
}

void thread_join(Mint_Thread* t)
{
    if (t == NULL) { return; }
    pthread_join(((Thread_Internal*)(t))->handle, NULL);
}

void thread_destroy(Mint_Thread* t)
{
    // pthreads reclaims kernal resources upon join
    if (((Thread_Internal*)(t))->heap_allocated)
    {
        freelist_free(memory_context.persistent_heap, (u8*)t);
    }
}

void thread_sleep_ms(u64 ms)
{
    struct timespec ts = { .tv_sec = (time_t)(ms / 1000), .tv_nsec = (long)((ms % 1000) * 1000000) };
    nanosleep(&ts, NULL);
}

u64 thread_current_id(void)
{
    return (u64)pthread_self();
}

void mutex_init(Mint_Mutex* m)    { pthread_mutex_init((pthread_mutex_t*)m->opaque, NULL); }
void mutex_lock(Mint_Mutex* m)    { pthread_mutex_lock((pthread_mutex_t*)m->opaque); }
void mutex_unlock(Mint_Mutex* m)  { pthread_mutex_unlock((pthread_mutex_t*)m->opaque); }
void mutex_destroy(Mint_Mutex* m) { pthread_mutex_destroy((pthread_mutex_t*)m->opaque); }

void cond_init(Mint_Cond* c) { pthread_cond_init((pthread_cond_t*)c->opaque, NULL); }

void cond_wait(Mint_Cond* c, Mint_Mutex* m)
{
    pthread_cond_wait((pthread_cond_t*)c->opaque, (pthread_mutex_t*)m->opaque);
}

b8 cond_timedwait(Mint_Cond* c, Mint_Mutex* m, u64 timeout_ms)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);

    ts.tv_sec  += (time_t)(timeout_ms / 1000);
    ts.tv_nsec += (long)((timeout_ms % 1000) * 1000000);
    if (ts.tv_nsec >= 1000000000)
    {
        ts.tv_sec  += 1;
        ts.tv_nsec -= 1000000000;
    }

    int result = pthread_cond_timedwait((pthread_cond_t*)c->opaque, (pthread_mutex_t*)m->opaque, &ts);
    return result == ETIMEDOUT;
}

void cond_signal(Mint_Cond* c)    { pthread_cond_signal((pthread_cond_t*)c->opaque); }
void cond_broadcast(Mint_Cond* c) { pthread_cond_broadcast((pthread_cond_t*)c->opaque); }
void cond_destroy(Mint_Cond* c)   { pthread_cond_destroy((pthread_cond_t*)c->opaque); }
