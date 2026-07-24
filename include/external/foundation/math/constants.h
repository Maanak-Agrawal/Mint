#pragma once

#define MINT_PI 3.14159265359f
#define HALF_PI ((MINT_PI) * 0.5)
#define TWO_PI ((MINT_PI) * 2)
#define MINT_EULER 2.718281828f
#define MINT_SQRT2 1.41421356237f
#define MINT_MIN(a, b) ((a) < (b) ? (a) : (b))
#define MINT_MAX(a, b) ((a) < (b) ? (b) : (a))
#define MINT_ABS(x) (((x) < 0) ? -(x) : (x))
#define MINT_CLAMP(x, min, max) (((x) < (min)) ? (min) : (((x) > (max)) ? (max) : (x)))
#define MINT_LERP(a, b, t) ((a) + ((b) - (a)) * t)
#define MINT_INV_LERP(a, b, x) (((x) - (a)) / ((b) - (a)))
#define MINT_SQUARE(x) ((x) * (x))
#define MINT_DEG_TO_RAD(x) ((x) * (MINT_PI / 180.0f))
#define MINT_RAD_TO_DEG(x) ((x) * (180.0f / MINT_PI))
#define MINT_EPSILON_F 0.000001f
#define MINT_EPSILON_D 0.000000000001f
#define MINT_SIGN(x) (((x) > 0) - ((x) < 0))
#define MINT_REMAP(x, a1, b1, a2, b2) ((a2) + (((x) - (a1)) / ((b1) - (a1))) * ((b2) - (a2)))
#define MINT_NEAR(a, b) (MINT_ABS((a) - (b)) < MINT_EPSILON)