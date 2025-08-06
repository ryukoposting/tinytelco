#pragma once

#include <stdint.h>
#include "stm32f7xx_hal.h"

uint32_t stm32f7_get_timclk(TIM_TypeDef const *tim);
uint32_t stm32f7_get_adcclk();
