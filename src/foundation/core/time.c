#include"platform/time.h"
#include"core/logger.h"

static Mint_Time g_start_time;
static b8 initialized = false;

void mint_time_init()
{
    g_start_time = time_now();
    initialized = true;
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

Mint_Time time_frequency()
{
    return 1000000000ull;
}

Mint_Time time_from_seconds(f64 s)
{
    if (s <= 0.0)
    {
        return 0;
    }
    return (Mint_Time)(s * 1000000000.0);
}

Mint_Time time_from_ms(f64 ms)
{
    if (ms <= 0.0)
    {
        return 0;
    }
    return (Mint_Time)(ms * 1000000.0);
}

