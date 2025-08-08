// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#pragma once

#include "fft.h"
#include <stdint.h>

#define PEAK_THRESHOLD_DB   10.0f
#define NOISE_RATIO_DB      15.0f

enum dtmf_bin {
    BIN_697,
    BIN_770,
    BIN_852,
    BIN_941,

    UPPER_BIN,
    BIN_1209 = UPPER_BIN,
    BIN_1336,
    BIN_1477,
    BIN_1633,
    N_BINS
};

int dtmf_detect_digit(FFT const *fft, size_t const *bins, char *digit);
