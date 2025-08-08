// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#pragma once

#include "stm32f7xx_hal.h"

#define N_TONE_GENERATORS   3
#define MULTIPLEXED_TONEGEN 1
#define SINE_DMA_BUF_LEN    512         // higher = lower CPU usage, higher memory usage
#define SINE_SCALE          255
#define SINE_LUT_SIZE       16384       // higher = better tone quality, higher memory usage


extern uint8_t sine_lut[SINE_LUT_SIZE];

struct tone_generator_hw {
    uint32_t dma_buf_0[SINE_DMA_BUF_LEN] __attribute__((aligned(32)));
    uint32_t dma_buf_1[SINE_DMA_BUF_LEN] __attribute__((aligned(32)));
    uint32_t timer_channel;
    uint32_t dma_channel;
    uint32_t dma_stream;
};
