// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#pragma once

#include "utils/macros.h"
#include <stdbool.h>

#if defined(XMC4700_RELAX)
#include "platform/xmc4700_relax/ringer_hw.h"
#elif defined(NUCLEO_F722ZE)
#include "platform/nucleo_f722ze/ringer_hw.h"
#else
#error Unsupported platform
#endif


struct ringer {
    struct ringer_hw hw;
    bool ringing;
};

#if MULTIPLEXED_RINGER
extern struct ringer ringers[N_RINGERS];
#endif


void ringer_init(void);
void ringer_start_ring(struct ringer *ringer);
void ringer_stop_ring(struct ringer *ringer);

#if MULTIPLEXED_RINGER
#endif

/* used by platform implementation */

/* platform-defined functions */
void ringer_platform_init(struct ringer_hw *hw);
void ringer_platform_start_ring(struct ringer_hw *hw);
void ringer_platform_stop_ring(struct ringer_hw *hw);

#if MULTIPLEXED_RINGER
void ringer_platform_attach(struct ringer_hw *ringer, struct linecard *linecard);
void ringer_platform_detach(struct ringer_hw *ringer);
size_t ringer_get_linecard_index(struct ringer *ringer);
#endif

size_t ringer_get_linecard_index(struct ringer *ringer);
size_t ringer_hw_get_linecard_index(struct ringer_hw *hw);
