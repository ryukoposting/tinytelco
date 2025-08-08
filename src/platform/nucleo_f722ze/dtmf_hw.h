// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#pragma once
#include "dtmf/dtmf.h"
#include "utils/os.h"
#include "stm32f7xx_hal.h"


#define N_DTMF_DECODERS         2
#define N_ADC_SAMPLES           256
#define MULTIPLEXED_DTMF        1


struct dtmf_decoder_hw {
    uint16_t adc_dma_buf[N_ADC_SAMPLES] __attribute__((aligned(32)));
    DMA_HandleTypeDef dma;
    ADC_HandleTypeDef adc;
};
