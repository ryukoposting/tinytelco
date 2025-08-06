#pragma once

#include <stdint.h>

#ifndef UNUSED
#define UNUSED(x_) ((void)(x_))
#endif

#ifndef CONTAINER_OF
#define CONTAINER_OF(ptr, type, member) ({\
    const typeof( ((type *)0)->member ) *__mptr = (ptr);\
    (type *)((char *)__mptr - offsetof(type,member));})
#endif

#ifndef ARRAY_LEN
#define ARRAY_LEN(X_) (sizeof(X_) / sizeof(X_[0]))
#endif


// replace other versions of DIV_ROUND_CLOSEST, many don't handle negative
// divisors correctly
#ifdef DIV_ROUND_CLOSEST
#undef DIV_ROUND_CLOSEST
#endif

#define UDIV_ROUND_CLOSEST(n_, d_) (\
    (((n_) + (d_)/2)/(d_)))

#define DIV_ROUND_CLOSEST(n_, d_) (\
    (((n_) < 0) == ((d_) < 0)) ? (((n_) + (d_)/2)/(d_)) : (((n_) - (d_)/2)/(d_)))

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
