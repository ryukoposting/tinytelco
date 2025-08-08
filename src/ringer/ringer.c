// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#include "ringer/ringer.h"
#include "linecard/linecard.h"


#if MULTIPLEXED_RINGER
struct ringer ringers[N_RINGERS] = {};
#endif


void ringer_init(void)
{
#if MULTIPLEXED_RINGER
    for (size_t i = 0; i < N_RINGERS; ++i) {
        ringer_platform_init(&ringers[i]);
    }
#else
    for (size_t i = 0; i < N_LINE_CARDS; ++i) {
        ringer_platform_init(&linecards[i].ringer.hw);
    }
#endif
}

void ringer_start_ring(struct ringer *ringer)
{
    if (!ringer->ringing) {
        ringer->ringing = true;
        ringer_platform_start_ring(&ringer->hw);
    }
}

void ringer_stop_ring(struct ringer *ringer)
{
    if (ringer->ringing) {
        ringer->ringing = false;
        ringer_platform_stop_ring(&ringer->hw);
    }
}

size_t ringer_get_linecard_index(struct ringer *ringer)
{
    struct linecard *linecard = CONTAINER_OF(ringer, struct linecard, ringer);
    return linecard_get_index(linecard);
}

size_t ringer_hw_get_linecard_index(struct ringer_hw *hw)
{
    struct ringer *ringer = CONTAINER_OF(hw, struct ringer, hw);
    return ringer_get_linecard_index(ringer);
}
