#pragma once
#include<stdint.h>

/*
 *  Fixed-width integer / float aliases used throughout Mint.
 *  Prefer these over raw stdint / float types in public APIs.
 */
typedef uint64_t u64;
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;

typedef int64_t i64;
typedef int32_t i32;
typedef int16_t i16;
typedef int8_t i8;

typedef float f32;
typedef double f64;

/*
 *  Boolean stored as u8. true/false are (b8) casts — not <stdbool.h>.
 */
typedef u8 b8;
#define false ((b8)(0))
#define true ((b8)(1))

#ifndef NULL
#define NULL (void*)(0)
#endif
