#pragma once

#include "utils/os.h"
#include <stdint.h>
#include <errno.h>

#define N_DTMF_SAMPLES          256

#if defined(XMC4700_RELAX)
#error Not yet implemented
#elif defined(NUCLEO_F722ZE)
#include "platform/nucleo_f722ze/dtmf_hw.h"
#else
#error Unsupported platform
#endif




struct dtmf_decoder {
    uint32_t decoded_number;
    struct dtmf_decoder_hw hw;
};


extern struct dtmf_decoder dtmf_decoders[N_DTMF_DECODERS];


void dtmf_init(void);

/* used by platform impl */
int dtmf_begin_vector_write(int n, TickType_t wait, float **vector);
void dtmf_end_vector_write(int n);

/* platform-defined functions */
void dtmf_platform_init(void);
uint32_t dtmf_platform_get_capture_rate(void);
uint32_t dtmf_platform_get_sample_rate(void);
