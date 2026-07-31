#pragma once
#include"core/types.h"
#include<stdalign.h>
#include<stddef.h>

typedef struct
{
    alignas(max_align_t) u8 storage[64];
} Mint_Thread;

typedef void* (*Mint_Thread_Function)(void* data); // data can be an arbitrarily sized struct. we can shove parameters into a struct and pull out paramaeters

Mint_Thread mint_thread_create(Mint_Thread_Function function, void* data);

void mint_thread_join(Mint_Thread thread);
void mint_thread_detach(Mint_Thread thread);

void mint_thread_sleep(u64 milliseconds);
void mint_thread_yield(void);

Mint_Thread mint_thread_current(void);
b8 mint_thread_equal(Mint_Thread a, Mint_Thread b);
void mint_thread_set_name(Mint_Thread thread, const char* name);
b8 mint_thread_valid(Mint_Thread thread);