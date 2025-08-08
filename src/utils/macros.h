// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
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

#ifndef DIV_ROUND_CLOSEST
#define DIV_ROUND_CLOSEST(n_, d_) (\
    (((n_) < 0) == ((d_) < 0)) ? (((n_) + (d_)/2)/(d_)) : (((n_) - (d_)/2)/(d_)))
#endif

#ifndef UDIV_ROUND_CLOSEST
#define UDIV_ROUND_CLOSEST(n_, d_) (\
    (((n_) + (d_)/2)/(d_)))
#endif

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif

#ifndef STRINGIFY
#define STRINGIFY_(x_)  # x_
#define STRINGIFY(x_) STRINGIFY_(x_)
#endif
