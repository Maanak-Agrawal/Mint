#pragma once
#include"core/types.h"

/*
 *  Mint_Time is nanoseconds. The clock domain depends on the source:
 *    - time_now()       → CLOCK_MONOTONIC (intervals; not calendar time)
 *    - time_now_wall()  → CLOCK_REALTIME (Unix epoch; for dates/logs)
 *  Do not pass time_now() to time_to_date(); use time_now_wall() instead.
 */
typedef u64 Mint_Time;

/*
 *  Calendar fields in the local timezone.
 *  month is 1–12; year is the full calendar year (e.g. 2026).
 */
typedef struct  {
    i32 year;
    i32 month;
    i32 day;

    i32 hour;
    i32 minute;
    i32 second;
} Mint_Date_Time;

/*
 *  Records the monotonic baseline used by mint_now(). Call once at startup.
 */
void mint_time_init();

/*
 *  Monotonic clock (nanoseconds). Suitable for deltas / mint_now().
 *  Not comparable to wall-clock / Unix epoch.
 */
Mint_Time time_now();

/*
 *  Wall-clock time (nanoseconds since Unix epoch). Suitable for time_to_date().
 *  May jump with timezone / NTP adjustments.
 */
Mint_Time time_now_wall();

/*
 *  Monotonic nanoseconds since mint_time_init().
 *  Undefined if mint_time_init() was never called.
 */
Mint_Time mint_now();

/*
 *  Ticks per second for Mint_Time — always 1e9 (nanosecond domain).
 */
Mint_Time time_frequency();

void mint_sleep(Mint_Time sleep);

/*
 *  Converts Mint_Time nanoseconds to seconds (f64).
 */
f64 time_to_s(Mint_Time time);

/*
 *  Converts Mint_Time nanoseconds to milliseconds (f64).
 */
f64 time_to_ms(Mint_Time time);

/*
 *  Converts seconds (f64) to Mint_Time nanoseconds.
 *  Values <= 0 return 0.
 */
Mint_Time time_from_seconds(f64 s);

/*
 *  Converts milliseconds (f64) to Mint_Time nanoseconds.
 *  Values <= 0 return 0.
 */
Mint_Time time_from_ms(f64 ms);

/*
 *  Calendar fields from a wall-clock Mint_Time (time_now_wall() or file mtime).
 *  Uses the local timezone. Do not pass time_now() here.
 */
Mint_Date_Time time_to_date(Mint_Time time);
