#include<time.h>
#include<errno.h>
#include"platform/time.h"

typedef struct timespec timespec;
typedef struct tm tm;

Mint_Time time_now()
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    Mint_Time time =  (Mint_Time)ts.tv_sec * 1000000000
                    + (Mint_Time)ts.tv_nsec;
    return time;
}

Mint_Time time_now_wall()
{
    timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    Mint_Time time =  (Mint_Time)ts.tv_sec * 1000000000
                    + (Mint_Time)ts.tv_nsec;
    return time;
}

Mint_Date_Time time_to_date(Mint_Time wall_time)
{
    time_t seconds = (time_t)(wall_time / 1000000000);
    tm date;
    localtime_r(&seconds, &date);
    return (Mint_Date_Time){
        .second = date.tm_sec,
        .minute = date.tm_min,
        .hour = date.tm_hour,

        .day = date.tm_mday,
        .month = date.tm_mon + 1,
        .year= 1900 + date.tm_year,
    };
}

void mint_sleep(Mint_Time sleep)
{
    if (sleep == 0)
        return;

    struct timespec req = {
        .tv_sec  = sleep / 1000000000ULL,
        .tv_nsec = sleep % 1000000000ULL,
    };

    while (nanosleep(&req, &req) == -1 && errno == EINTR)
    {
        // Continue sleeping for the remaining time.
    }

}
