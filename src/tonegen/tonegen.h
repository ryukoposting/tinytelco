// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#pragma once

#include "tonegen/sine.h"

#if defined(XMC4700_RELAX)
#include "platform/xmc4700_relax/tonegen_hw.h"
#elif defined(NUCLEO_F722ZE)
#include "platform/nucleo_f722ze/tonegen_hw.h"
#else
#error Unsupported platform
#endif


enum tone {
    TONE_NONE,
    TONE_DIAL,       // ready to accept keypresses
    TONE_BUSY,       // dialed number is busy
    TONE_REORDER,    // trunk full
    TONE_RINGING,    // ringing target phone
    TONE_OFF_HOOK,   // left your phone off the hook
    TONE_TEST1,
};

struct tone_generator {
    enum tone current_tone;
    struct sine sines[4];
    unsigned state;
    unsigned tick;
    unsigned period;
    unsigned on;
    struct tone_generator_hw hw;
};


extern struct tone_generator tone_generators[N_TONE_GENERATORS];


void tonegen_init(void);
void tonegen_set_tone(struct tone_generator *tg, enum tone t);

/* used by platform implementation */
uint32_t tonegen_get_next(struct tone_generator *tg);

/* platform-defined functions */
void tonegen_platform_init(void);
uint32_t tonegen_platform_get_clock_frequency(void); // in Hz
void tonegen_platform_set_tone(struct tone_generator *tg);
void tonegen_platform_attach(struct tone_generator_hw *hw, int trunk_id);
void tonegen_platform_detach(struct tone_generator_hw *hw);
