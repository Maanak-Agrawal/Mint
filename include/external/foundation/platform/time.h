#pragma once
#include"core/types.h"

/*
 *  Mint_Time is nanoseconds. The clock domain depends on the source:
 *    - time_now()       → CLOCK_MONOTONIC (intervals; not calendar time)
 *    - time_now_wall()  → CLOCK_REALTIME (Unix epoch; for dates/logs)
 *  Do not pass time_now() to time_to_date(); use time_now_wall() instead.
 */
typedef u64 Mint_Time;

typedef struct  {
    i32 year;
    i32 month;
    i32 day;

    i32 hour;
    i32 minute;
    i32 second;
} Mint_Date_Time;

void mint_time_init();

/*
 *  Monotonic clock (nanoseconds). Suitable for deltas / mint_now().
 *  Not comparable to wall-clock / Unix epoch.
 */
Mint_Time time_now();

/*
 *  Wall-clock time (nanoseconds since Unix epoch). Suitable for time_to_date().
 *  May jump backwards with timezone / NTP adjustments.
 */
Mint_Time time_now_wall();

/*
 *  Returns the time since the program start (monotonic).
 */
Mint_Time mint_now();

/*
 *  Ticks per second (resolution) — nanoseconds domain (1e9).
 */
Mint_Time time_frequency();

/*
 *  Returns a conversion from nanoseconds to seconds 
 *  Will only work on nanoseconds (Mint_Time)
 *  If units other than nanoseconds are used, the returned value will be meaningless
 */
f64 time_to_s(Mint_Time time);

/*
 *  Returns a conversion from nanoseconds to milliseconds
 *  Will only work on nanoseconds (Mint_Time)
 *  If units other than nanoseconds are used, the returned value will be meaningless
 */
f64 time_to_ms(Mint_Time time);

/*
 *  Will only work on actual seconds.
 *  If units other than seconds are used, the returned value will be meaningless
 */
Mint_Time time_from_seconds(f64 s);

/*
 *  Will only work on milliseconds (Mint_Time)
 *  If units other than milliseconds are used, the returned value will be meaningless
 */
Mint_Time time_from_ms(f64 ms);

/*
 *  Calendar fields from a wall-clock Mint_Time (time_now_wall()).
 */
Mint_Date_Time time_to_date(Mint_Time time);

