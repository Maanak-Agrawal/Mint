#include<windows.h>
#include<timeapi.h>
#include"platform/time.h"

#define WINDOWS_TO_UNIX_EPOCH 116444736000000000ULL

static LARGE_INTEGER frequency;
static HANDLE sleep_timer = NULL;
static b8 initialized = false;

void time_init()
{
    if (initialized)
    {
        return;
    }

    QueryPerformanceFrequency(&frequency);

    timeBeginPeriod(1);

    sleep_timer = CreateWaitableTimer(NULL, TRUE, NULL);

    initialized = true;
}

void time_shutdown()
{
    if (!initialized)
    {
        time_init();
        return;
    }

    if (sleep_timer)
    {
        CloseHandle(sleep_timer);
        sleep_timer = NULL;
    }

    timeEndPeriod(1);

    initialized = false;
}

Mint_Time time_now()
{
    if (!initialized)
    {
        time_init();
    }

    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);

    return (Mint_Time)( (counter.QuadPart * 1000000000ULL) / frequency.QuadPart );
}

Mint_Time time_now_wall()
{
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);

    ULARGE_INTEGER value;
    value.HighPart = ft.dwHighDateTime;
    value.LowPart = ft.dwLowDateTime;

    return (Mint_Time)((value.QuadPart - WINDOWS_TO_UNIX_EPOCH) * 100);
}

Mint_Date_Time time_to_date(Mint_Time wall_time)
{
    time_t seconds = (time_t)(wall_time / 1000000000ULL);

    FILETIME ft;
    ULARGE_INTEGER value;

    value.QuadPart = WINDOWS_TO_UNIX_EPOCH + ((u64)seconds * 10000000ULL);
    ft.dwLowDateTime = value.LowPart;
    ft.dwHighDateTime = value.HighPart;

    SYSTEMTIME utc;
    SYSTEMTIME local;

    FileTimeToSystemTime(&ft, &utc);
    SystemTimeToTzSpecificLocalTime(NULL, &utc, &local);

    return (Mint_Date_Time){
        .second = local.wSecond,
        .minute = local.wMinute,
        .hour   = local.wHour,

        .day   = local.wDay,
        .month = local.wMonth,
        .year  = local.wYear,
    };
}

void mint_sleep(Mint_Time sleep)
{
    if (sleep == 0)
    {
        return;
    }

    if (!sleep_timer)
    {
        return;
    }

    LARGE_INTEGER duration;
    duration.QuadPart = -(LONGLONG)((sleep + 99) / 100);

    if (SetWaitableTimer(sleep_timer, &duration, 0, NULL, NULL, FALSE))
    {
        WaitForSingleObject(sleep_timer, INFINITE);
    }
}
