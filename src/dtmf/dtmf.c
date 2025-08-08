// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#include "dtmf/dtmf.h"
#include "dtmf/detect.h"
#include "utils/macros.h"
#include "fft.h"
#include <stddef.h>
#include <stdio.h>
#include <limits.h>
#include <string.h>


#define PRESS_THRESHOLD_MSEC        80
#define RELEASE_THRESHOLD_MSEC      40


struct dtmf_sample_vec {
    StaticSemaphore_t read_state;
    StaticSemaphore_t write_state;
    SemaphoreHandle_t read;
    SemaphoreHandle_t write;
    float values[N_DTMF_SAMPLES];
};

static int dtmf_press_threshold_msec = 1;
static int dtmf_release_threshold_msec = 1;
struct dtmf_decoder dtmf_decoders[N_DTMF_DECODERS];
static struct dtmf_sample_vec dtmf_sample_vecs[N_DTMF_DECODERS] = {};
static StaticTask_t dtmf_thread_task;
static uint32_t dtmf_thread_stack[configMINIMAL_STACK_SIZE + 256];
static struct {
    uint16_t blocks[FFT_STAGES];
    uint16_t butterflies[FFT_STAGES];
    uint16_t bit_reversed[FFT_POINT];
    Complex w[FFT_POINT_2];
    float win[FFT_POINT];
} kfft;


static void dtmf_prepare_fft();
static void dtmf_push_digit(int digit, struct dtmf_decoder *dtmf);
static void dtmf_thread(void *);


void dtmf_init(void)
{
    dtmf_platform_init();

    for (size_t i = 0; i < N_DTMF_DECODERS; ++i) {
        dtmf_sample_vecs[i].read = xSemaphoreCreateBinaryStatic(
            &dtmf_sample_vecs[i].read_state);
        dtmf_sample_vecs[i].write = xSemaphoreCreateBinaryStatic(
            &dtmf_sample_vecs[i].write_state);
        xSemaphoreGive(dtmf_sample_vecs[i].write);
    }

    xTaskCreateStatic(
        dtmf_thread,
        "dtmf",
        ARRAY_LEN(dtmf_thread_stack),
        NULL,
        configMAX_PRIORITIES - 2,
        dtmf_thread_stack,
        &dtmf_thread_task
    );
}

void dtmf_reset(struct dtmf_decoder *dtmf)
{
    dtmf->n_digits = 0;
#ifndef NDEBUG
    memset(dtmf->digits, 0, sizeof(dtmf->digits));
#endif
}

int dtmf_begin_vector_write(int n, TickType_t wait, float **vector)
{
    assert(n >= 0 && n < N_DTMF_DECODERS);

    if (xSemaphoreTake(dtmf_sample_vecs[n].write, wait) == pdTRUE) {
        *vector = dtmf_sample_vecs[n].values;
        return 0;
    } else {
        return -EAGAIN;
    }
}

void dtmf_end_vector_write(int n)
{
    assert(n >= 0 && n < N_DTMF_DECODERS);

    xSemaphoreGive(dtmf_sample_vecs[n].read);
}

static void dtmf_push_digit(int digit, struct dtmf_decoder *dtmf)
{
    if (digit != dtmf->pressed) {
        dtmf->pressed = digit;
        dtmf->debounce = 1;
    } else {
        dtmf->debounce += 1;
    }

    int threshold = digit
        ? dtmf_release_threshold_msec
        : dtmf_press_threshold_msec;

    if (dtmf->debounce != threshold) {
        return;
    } else if (!digit) {
        dtmf->space = true;
        return;
    } else if (!dtmf->space) {
        return;
    }

    dtmf->space = false;

    dtmf->digits[dtmf->n_digits % ARRAY_LEN(dtmf->digits)] = digit;

    ++dtmf->n_digits;
}

static void dtmf_prepare_fft()
{
    static_assert(FFT_POINT == N_DTMF_SAMPLES);
    fft_BlockPerStage(kfft.blocks);
    fft_ButterfliesPerBlocks(kfft.butterflies);
    fft_BitReversedLUT(kfft.bit_reversed);
    fft_TwiddleFactor(kfft.w);
    fft_Window(FFT_WIN_RECTANGLE, kfft.win);
}

static void dtmf_thread(void *unused)
{
    UNUSED(unused);

    // keep the bigger buffers out of the thread stack
    static Complex data_complex[FFT_POINT];
    static FFT fft[FFT_POINT_2];

    dtmf_prepare_fft();

    dtmf_press_threshold_msec =
        dtmf_platform_get_capture_rate() * PRESS_THRESHOLD_MSEC / 1000;
    dtmf_release_threshold_msec =
        dtmf_platform_get_capture_rate() * RELEASE_THRESHOLD_MSEC / 1000;

    assert(dtmf_press_threshold_msec > 0);
    assert(dtmf_release_threshold_msec > 0);

    float const fft_step =
        (float)dtmf_platform_get_sample_rate() / (float)N_DTMF_SAMPLES;
    size_t const bins[N_BINS] = {
        [BIN_697] = roundf(697.0f / fft_step),
        [BIN_770] = roundf(770.0f / fft_step),
        [BIN_852] = roundf(852.0f / fft_step),
        [BIN_941] = roundf(941.0f / fft_step),
        [BIN_1209] = roundf(1209.0f / fft_step),
        [BIN_1336] = roundf(1336.0f / fft_step),
        [BIN_1477] = roundf(1477.0f / fft_step),
        [BIN_1633] = roundf(1633.0f / fft_step),
    };

    // validate bins
    for (size_t i = 1; i < N_BINS; ++i) {
        assert(bins[i] > bins[i - 1]);
        assert(bins[i] > 3);
        assert(bins[i] < FFT_POINT_2 - 3);
    }

    size_t chan = 0;
    TickType_t wait = pdTICKS_TO_MS(0);
    size_t consecutive_timeouts = 0;
    for (;; chan = (chan + 1) % N_DTMF_DECODERS) {
        struct dtmf_sample_vec *vec = &dtmf_sample_vecs[chan];

        // enter a blocking delay if none of the buffers are available
        // otherwise, poll continuously
        if (xSemaphoreTake(vec->read, wait) == pdFALSE) {
            ++consecutive_timeouts;
            if (consecutive_timeouts >= N_DTMF_DECODERS) {
                wait = portMAX_DELAY;
            } else {
                wait = pdTICKS_TO_MS(0);
            }
            continue;
        } else {
            wait = pdTICKS_TO_MS(0);
            consecutive_timeouts = 0;
        }

        fft_DataToComplex(vec->values, kfft.win,
            data_complex, kfft.bit_reversed);
        xSemaphoreGive(vec->write);

        // compute FFT
        fft_Compute(data_complex, kfft.w, kfft.blocks, kfft.butterflies);
        fft_ComplexToMagnPhase(data_complex, fft, 1);
        fft_ComplexTodB(data_complex, fft);

        char digit = '\0';
        dtmf_detect_digit(fft, bins, &digit);
        dtmf_push_digit(digit, &dtmf_decoders[chan]);
    }
}
