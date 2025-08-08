// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#pragma once

#include "stm32f7xx_hal.h"


#define N_RINGERS           8
#define MULTIPLEXED_RINGER  0


struct ringer_hw {
    GPIO_TypeDef *fr_port;
    GPIO_TypeDef *en_port;
    uint32_t fr_pin;
    uint32_t en_pin;
    uint32_t tim_chn;
};
