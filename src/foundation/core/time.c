#include"platform/time.h"
#include"core/logger.h"
static Mint_Time g_start_time;

void mint_time_init()
{
    g_start_time = time_now();
    ENGINE_INFO("Initialized Time");
}

Mint_Time mint_now()
{
    return time_now() - g_start_time;
}

f64 time_to_s(Mint_Time time)
{
    return (f64)time / 1000000000.0;
}

f64 time_to_ms(Mint_Time time)
{
    return (f64)time / 1000000;
}

