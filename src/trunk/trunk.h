// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#pragma once

#include "dtmf/dtmf.h"
#include "tonegen/tonegen.h"
#include "ringer/ringer.h"
#include "linecard/linecard.h"


struct trunk {
    struct linecard *originator;
    struct linecard *receiver;
#if MULTIPLEXED_TONEGEN
    struct tone_generator *tonegen;
#endif
#if MULTIPLEXED_DTMF
    struct dtmf_decoder *dtmf;
#endif
};


void trunk_init(void);


void trunk_platform_init(void);
