// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#pragma once

#include <stdint.h>
#include "stm32f7xx_hal.h"

uint32_t stm32f7_get_timclk(TIM_TypeDef const *tim);
uint32_t stm32f7_get_adcclk();
