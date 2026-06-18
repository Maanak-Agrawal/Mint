#pragma once
#include"core/types.h"

/*
 *  Mint_Time represents nanoseconds since Unix epoch
 *
 *  All conversion helpers assume the value is a valid Mint_Time.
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

void mint_time_initialize();

/*
 *  Returns the current real world time (monotonic, like a gyro)
 */
Mint_Time time_now();

/*
 *  Returns the current real world time (wall, meaning it can go backwards for whatever reason. e.g. time zone changes);
 */
Mint_Time time_now_wall();

/*
 *  Returns the time since the program start
 */
Mint_Time mint_now();

/*
 *  Ticks per second (resolution)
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

Mint_Date_Time time_to_date(Mint_Time time);

