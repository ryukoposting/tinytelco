// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#pragma once

#include "utils/os.h"
#include <stdint.h>
#include <errno.h>
#include <stdbool.h>

#define N_DTMF_SAMPLES          256
#define N_DTMF_DIGITS           20

#if defined(XMC4700_RELAX)
#error Not yet implemented
#elif defined(NUCLEO_F722ZE)
#include "platform/nucleo_f722ze/dtmf_hw.h"
#else
#error Unsupported platform
#endif


struct dtmf_decoder {
    struct dtmf_decoder_hw hw;
    char digits[N_DTMF_DIGITS];
    char pressed;
    int debounce;
    bool space;
    size_t n_digits;
};


extern struct dtmf_decoder dtmf_decoders[N_DTMF_DECODERS];


void dtmf_init(void);
void dtmf_reset(struct dtmf_decoder *dtmf);

/* used by platform impl */
int dtmf_begin_vector_write(int n, TickType_t wait, float **vector);
void dtmf_end_vector_write(int n);

/* platform-defined functions */
void dtmf_platform_init(void);
uint32_t dtmf_platform_get_capture_rate(void);
uint32_t dtmf_platform_get_sample_rate(void);

void dtmf_platform_attach(struct dtmf_decoder_hw *hw, int trunk_id);
void dtmf_platform_detach(struct dtmf_decoder_hw *hw);
