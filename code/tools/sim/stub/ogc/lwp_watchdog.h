#pragma once
#include <gctypes.h>
static inline u64 gettime() { static u64 t; return t += 1000; }
#define ticks_to_millisecs(t) (t)
#define ticks_to_microsecs(t) (t)
