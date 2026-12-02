#ifndef TEST_MATH_H
#define TEST_MATH_H

double sqrt(double);
static inline float sqrtf(float x) { return (float)sqrt((double)x); }
static inline float fabsf(float x) { return x < 0.0f ? -x : x; }
static inline long lroundf(float x)
{
  return (long)(x < 0.0f ? x - 0.5f : x + 0.5f);
}

#endif
