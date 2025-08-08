// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#include "tonegen/tonegen.h"
#include <limits.h>

#define TONE_GEN_PERIOD(msec_) \
    (tonegen_platform_get_clock_frequency() / 1000 * (msec_))


static void tonegen_set_sines(struct tone_generator *tg);


struct tone_generator tone_generators[N_TONE_GENERATORS] = {0};


void tonegen_init(void)
{
    tonegen_platform_init();
}


void tonegen_set_tone(struct tone_generator *tg, enum tone t)
{
    if (tg->current_tone == t) {
        return; // no change
    }

    tg->current_tone = t;
    tonegen_set_sines(tg);
    tonegen_platform_set_tone(tg);
}

static void tonegen_set_sines(struct tone_generator *tg)
{
    tg->tick = 0;

    switch (tg->current_tone) {
    case TONE_DIAL:
        sine_set_frequency(&tg->sines[0], 350);
        sine_set_frequency(&tg->sines[1], 440);
        tg->period = UINT_MAX;
        tg->on = UINT_MAX;
        tg->state = 2;
        break;

    case TONE_BUSY:
        sine_set_frequency(&tg->sines[0], 480);
        sine_set_frequency(&tg->sines[1], 620);
        tg->period = TONE_GEN_PERIOD(1000);
        tg->on = TONE_GEN_PERIOD(500);
        tg->state = 2;
        break;

    case TONE_REORDER:
        sine_set_frequency(&tg->sines[0], 480);
        sine_set_frequency(&tg->sines[1], 620);
        tg->period = TONE_GEN_PERIOD(500);
        tg->on = TONE_GEN_PERIOD(250);
        tg->state = 2;
        break;

    case TONE_RINGING:
        sine_set_frequency(&tg->sines[0], 440);
        sine_set_frequency(&tg->sines[1], 480);
        tg->period = TONE_GEN_PERIOD(6000);
        tg->on = TONE_GEN_PERIOD(2000);
        tg->state = 2;
        break;

    case TONE_OFF_HOOK:
        sine_set_frequency(&tg->sines[0], 1400);
        sine_set_frequency(&tg->sines[1], 2060);
        sine_set_frequency(&tg->sines[2], 2450);
        sine_set_frequency(&tg->sines[3], 2600);
        tg->period = TONE_GEN_PERIOD(200);
        tg->on = TONE_GEN_PERIOD(100);
        tg->state = 4;
        break;

    case TONE_TEST1:
        sine_set_frequency(&tg->sines[0], 440);
        tg->period = UINT_MAX;
        tg->on = UINT_MAX;
        tg->state = 1;
        break;

    default:
        tg->period = UINT_MAX;
        tg->on = UINT_MAX;
        tg->state = 0;
        break;
    }
}


uint32_t tonegen_get_next(struct tone_generator *tg)
{
    ++tg->tick;

    if (tg->period == tg->tick) {
        tg->tick = 0;
    } else if (tg->tick > tg->on) {
        return 0;
    }

    uint32_t result = 0;
    for (size_t i = 0; i < tg->state; ++i) {
        result += sine_next(&tg->sines[i]);
    }
    return result / tg->state;
}
