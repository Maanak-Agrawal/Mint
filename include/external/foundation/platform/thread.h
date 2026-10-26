#pragma once
#include"core/types.h"
#include<stdalign.h>

#if defined(_WIN32)
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
    #define MINT_THREAD_ALIGN _Alignas(_Alignof(HANDLE))
    #define MINT_MUTEX_ALIGN  _Alignas(_Alignof(CRITICAL_SECTION))
    #define MINT_COND_ALIGN   _Alignas(_Alignof(CONDITION_VARIABLE))
#elif defined(__unix__) || defined(__APPLE__)
    #include <pthread.h>
    #define MINT_THREAD_ALIGN _Alignas(_Alignof(pthread_t))
    #define MINT_MUTEX_ALIGN  _Alignas(_Alignof(pthread_mutex_t))
    #define MINT_COND_ALIGN   _Alignas(_Alignof(pthread_cond_t))
#else
    #error "Unsupported platform for Mint threading"
#endif


typedef struct Mint_Thread { MINT_THREAD_ALIGN u8 opaque[32]; } Mint_Thread;   // opaque (implementation differs between Posix and Windows)

typedef struct { MINT_MUTEX_ALIGN u8 opaque[64]; } Mint_Mutex;
typedef struct { MINT_COND_ALIGN u8 opaque[64]; } Mint_Cond;

typedef void (*Mint_Thread_Fn)(void* user_data);

/// @brief Used within thread_create_into, unnecessary in 99% of cases. Used internally by thread_create functions to launch threads.
typedef struct
{
    Mint_Thread_Fn fn;
    void* user_data;
    b8 heap_allocated;
} Thread_Launch_Data;

u32 get_cpu_cores();

Mint_Thread* thread_create(Mint_Thread_Fn fn, void* user_data);
void         thread_create_into(Mint_Thread* out_thread, Thread_Launch_Data* out_launch, Mint_Thread_Fn fn, void* user_data);
void         thread_join(Mint_Thread* t);
void         thread_destroy(Mint_Thread* t);
void         thread_sleep_ms(u64 ms);
u64          thread_current_id(void);

void mutex_init(Mint_Mutex* m);
void mutex_lock(Mint_Mutex* m);
void mutex_unlock(Mint_Mutex* m);
void mutex_destroy(Mint_Mutex* m);

void cond_init(Mint_Cond* c);
void cond_wait(Mint_Cond* c, Mint_Mutex* m);
b8   cond_timedwait(Mint_Cond* c, Mint_Mutex* m, u64 timeout_ms); // true if it woke due to timeout
void cond_signal(Mint_Cond* c);
void cond_broadcast(Mint_Cond* c);
void cond_destroy(Mint_Cond* c);
