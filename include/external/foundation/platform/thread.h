#pragma once

#include "core/types.h"

typedef struct Mint_Thread Mint_Thread;   // opaque (implementation differs between Posix and Windows)

typedef struct { u8 opaque[64]; } Mint_Mutex;
typedef struct { u8 opaque[64]; } Mint_Cond;

typedef void (*Mint_Thread_Fn)(void* user_data);

Mint_Thread* thread_create(Mint_Thread_Fn fn, void* user_data);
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