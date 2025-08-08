// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#pragma once

#include <stdint.h>
#include "xmc_ccu4.h"

#define N_TONE_GENERATORS   2

#define SINE_LUT_SIZE       16384

extern uint8_t const sine_lut[SINE_LUT_SIZE];

struct tone_generator_hw {
};
