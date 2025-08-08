// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#pragma once

#include <stdint.h>
#include <stddef.h>

#if SINE_CMSIS
#include "arm_math.h"
#endif

struct sine {
#if SINE_CMSIS
    float32_t i;
    float32_t step;
#else
    unsigned i;
    unsigned step;
#endif
};

void sine_set_frequency(struct sine *s, unsigned frequency);
uint32_t sine_next(struct sine *s);
