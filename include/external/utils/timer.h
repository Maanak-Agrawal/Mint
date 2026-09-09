#pragma once
#include "core/frame.h"

typedef f32 (*Mint_Time_Fn)();
typedef struct
{
    Mint_Time_Fn time_fn;
    f32 duration;
    f32 elapsed;
} Mint_Timer;

#define MINT_TIMER_CREATE(duration) mint_timer_create(duration, mint_dt)
Mint_Timer mint_timer_create(f32 duration, Mint_Time_Fn time_fn);
void mint_timer_tick(Mint_Timer* timer);
b8 mint_timer_expired(Mint_Timer* timer);
f32 mint_timer_remaining(Mint_Timer* timer);
