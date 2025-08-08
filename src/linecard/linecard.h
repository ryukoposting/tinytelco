// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#pragma once

#include "dtmf/dtmf.h"
#include "ringer/ringer.h"
#include "tonegen/tonegen.h"
#include "utils/macros.h"
#include <stdbool.h>

#if defined(XMC4700_RELAX)
#error Not yet implemented
#elif defined(NUCLEO_F722ZE)
#include "platform/nucleo_f722ze/linecard_hw.h"
#else
#error Unsupported platform
#endif

struct linecard {
    struct linecard_hw hw;
#if !MULTIPLEXED_RINGER
    struct ringer ringer;
#endif
    bool off_hook;
};


extern struct linecard linecards[N_LINE_CARDS];


void linecard_init(void);
bool linecard_get_hook_status(struct linecard *linecard);


void linecard_platform_init(struct linecard_hw *hw);
void linecard_platform_report_hook_status(bool hook, struct linecard *linecard);


static inline size_t linecard_get_index(struct linecard *linecard)
{
    return linecard - linecards;
}

static inline size_t linecard_hw_get_index(struct linecard_hw *hw)
{
    return linecard_get_index(CONTAINER_OF(hw, struct linecard, hw));
}
