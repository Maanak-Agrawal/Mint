#include "utils/timer.h"

Mint_Timer mint_timer_create(f32 duration, Mint_Time_Fn time_fn)
{
    return (Mint_Timer){
        .duration = duration,
        .elapsed = 0.0f,
        .time_fn = time_fn
    };
}

void mint_timer_tick(Mint_Timer* timer)
{
    timer->elapsed += timer->time_fn();
}

b8 mint_timer_expired(Mint_Timer* timer)
{
    return (timer->elapsed >= timer->duration);
}

f32 mint_timer_remaining(Mint_Timer* timer)
{
    return (timer->duration - timer->elapsed);
}
