#define _GNU_SOURCE

#include"platform/thread.h"
#include<pthread.h>
#include<sched.h>
#include<time.h>
#include<string.h>

static inline pthread_t* handle(const Mint_Thread* thread)
{
    return (pthread_t*)thread->storage;
}

Mint_Thread mint_thread_create(const Mint_Thread_Function function, void* data)
{
    Mint_Thread thread = {0};

    int result = pthread_create(
        handle(&thread),
        NULL,
        function,
        data
    );

    if (result != 0)
    {
        return (Mint_Thread){0};
    }

    return thread;
}

void mint_thread_join(const Mint_Thread thread)
{
    pthread_join(*handle(&thread), NULL);
}

void mint_thread_detach(const Mint_Thread thread)
{
    pthread_detach(*handle(&thread));
}

void mint_thread_sleep(u64 milliseconds)
{
    struct timespec ts;
    ts.tv_sec = milliseconds / 1000;
    ts.tv_nsec = (milliseconds % 1000) * 1000000ULL;

    nanosleep(&ts, NULL);
}

void mint_thread_yield(void)
{
    sched_yield();
}

Mint_Thread mint_thread_current(void)
{
    Mint_Thread thread = {0};

    *handle(&thread) = pthread_self();

    return thread;
}

b8 mint_thread_equal(Mint_Thread a, Mint_Thread b)
{
    return pthread_equal(
        *handle(&a),
        *handle(&b));
}

void mint_thread_set_name(Mint_Thread thread, const char* name)
{
    if (mint_thread_equal(thread, mint_thread_current()))
    {
        pthread_setname_np(pthread_self(), name);
    }
}

b8 mint_thread_valid(Mint_Thread thread)
{
    pthread_t invalid = {0};

    return memcmp(
        handle(&thread),
        &invalid,
        sizeof(pthread_t)) != 0;
}

