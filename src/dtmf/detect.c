// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#include "dtmf/detect.h"
#include "utils/macros.h"
#include <assert.h>


/*      1209    1336    1477    1633
  697    1       2       3       A
  770    4       5       6       B
  852    7       8       9       C
  941    *       0       #       D  */


#pragma GCC optimize("O3")

int dtmf_detect_digit(FFT const *fft, size_t const *bins, char *digit)
{
    static char const dtmf_key_tbl[] = {
        '1', '2', '3', 'A',
        '4', '5', '6', 'B',
        '7', '8', '9', 'C',
        '*', '0', '#', 'D'
    };

    *digit = '\0';

    // average amplitude across full spectrum
    float noise_floor = 0;

    // the next bin to analyze
    enum dtmf_bin ibin = 0;

    // peak detection filter
    float const weights[7] = { 1.7, 0.9, 0.4, 0, 0.4, 0.9, 1.7 };
    float const div = 6.0f; // sum of weights

    // peak sizes detected at each bin
    float amplitudes[N_BINS] = {};
    float peaks[N_BINS] = {};

    enum dtmf_bin lower_peak = N_BINS;

    size_t const window = FFT_POINT_2 - (ARRAY_LEN(weights) / 2);

    for (size_t i = 1 + (ARRAY_LEN(weights) / 2); i < window; ++i) {
        enum dtmf_bin bin;
        if (i == bins[ibin]) {
            bin = ibin++;
        } else {
            noise_floor += fft[i].dB;
            continue;
        }

        // reached a bin, apply peak detection filter
        if (bin < N_BINS) {
            float shift = 0.0;
            size_t j = i - (ARRAY_LEN(weights) / 2);
            for (size_t wi = 0; wi < ARRAY_LEN(weights); ++wi, ++j) {
                shift += weights[wi] * fft[j].dB;
            }

            shift /= div;
            peaks[bin] = fft[i].dB - shift;
            amplitudes[bin] = fft[i].dB;
        }

        // check the lower bin now, before wasting a bunch of time iterating
        if (bin == UPPER_BIN) {
            for (size_t b = 0; b < UPPER_BIN; ++b) {
                if (peaks[b] < PEAK_THRESHOLD_DB) {
                    continue;
                }
                if (lower_peak != N_BINS) {
                    // multiple peaks detected among the lower bins, no keypress
                    return 0;
                }

                lower_peak = b;
            }
            if (lower_peak == N_BINS) {
                // no lower peak detected, no keypress
                return 0;
            }
        }
    }

    assert(ibin == N_BINS);
    noise_floor /= (float)(FFT_POINT_2 - N_BINS);

    enum dtmf_bin upper_peak = N_BINS;

    // check the upper bins
    for (size_t b = UPPER_BIN; b < N_BINS; ++b) {
        if (peaks[b] < PEAK_THRESHOLD_DB) {
            continue;
        }
        if (upper_peak != N_BINS) {
            // multiple peaks detected among the upper bins, no keypress
            return 0;
        }
        upper_peak = b;
    }
    if (upper_peak == N_BINS) {
        // no upper peak detected, no keypress
        return 0;
    }

    if (amplitudes[lower_peak] <= noise_floor + NOISE_RATIO_DB) {
        // lower peak didn't meet the noise threshold
        return 0;
    } else if (amplitudes[upper_peak] <= noise_floor + NOISE_RATIO_DB) {
        // upper peak didn't meet the noise threshold
        return 0;
    }

    int key_i = (lower_peak * UPPER_BIN) + upper_peak - UPPER_BIN;

    *digit = dtmf_key_tbl[key_i];

    // fprintf(stderr, "%u: %c lp=%.2f la=%.2f hp=%.2f ha=%.2f\n", chan, *digit,
    //     peaks[lower_peak], amplitudes[lower_peak] - noise_floor,
    //     peaks[upper_peak], amplitudes[upper_peak] - noise_floor);

    return key_i + 1;
}