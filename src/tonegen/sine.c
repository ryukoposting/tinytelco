// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#include "tonegen/tonegen.h"

#if SINE_CMSIS
#else
#ifndef SINE_LUT_UPSCALE
#define SINE_LUT_UPSCALE 1
#elif SINE_LUT_UPSCALE < 1
#error SINE_LUT_UPSCALE must be greater than or equal to 1
#endif
#endif

#pragma GCC optimize("O3")


#if SINE_CMSIS
static float32_t sine_get_step(unsigned frequency)
{
    float32_t base = tonegen_platform_get_clock_frequency();
    float32_t freq = frequency;

    return ((float32_t)2.0 * PI * freq) / base;
}`
#else
static unsigned sine_get_step(unsigned frequency)
{
    unsigned base = tonegen_platform_get_clock_frequency();

    return ((frequency * SINE_LUT_SIZE * SINE_LUT_UPSCALE) + (base / 2)) / base;
}
#endif

void sine_set_frequency(struct sine *s, unsigned frequency)
{
    if (frequency == 0) {
        s->step = 0;
        return;
    }

#if SINE_CMSIS
    float32_t step = sine_get_step(frequency);
#else
    unsigned step = sine_get_step(frequency);
#endif
    if (step != s->step) {
        s->i = 0;
        s->step = step;
    }
}

uint32_t sine_next(struct sine *s)
{
    if (s->step == 0) {
        return 0;
    }

    s->i += s->step;

#if SINE_CMSIS
    // float32_t value = arm_sin_f32(s->i);
    float32_t value = sinf(s->i);
    value += 1.0;
    value *= (float32_t)SINE_SCALE;
    value /= 2.0;
    if (value <= 0.0) {
        return 0;
    } else if (value >= (float32_t)SINE_SCALE) {
        return SINE_SCALE;
    } else {
        return (uint32_t)value;
    }
#else
#if SINE_LUT_UPSCALE > 1
    s->i %= (SINE_LUT_SIZE * SINE_LUT_UPSCALE);

    size_t low = s->i / SINE_LUT_UPSCALE;
    size_t high = (s->i + SINE_LUT_UPSCALE - 1) / SINE_LUT_UPSCALE;

    uint32_t high_weight = s->i % SINE_LUT_UPSCALE;
    uint32_t low_weight = SINE_LUT_UPSCALE - high_weight;

    return ((sine_lut[high] * high_weight)
        + (sine_lut[low] * low_weight))/ SINE_LUT_UPSCALE;
#else
    s->i %= SINE_LUT_SIZE;
    return sine_lut[s->i];
#endif
#endif
}
