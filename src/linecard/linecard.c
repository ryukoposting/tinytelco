// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#include "linecard/linecard.h"
#include "utils/os.h"


struct linecard linecards[N_LINE_CARDS] = {};


void linecard_init(void)
{
    for (size_t i = 0; i < N_LINE_CARDS; ++i) {
        linecard_platform_init(&linecards[i].hw);
    }
}

bool linecard_get_hook_status(struct linecard *linecard)
{
    return linecard->off_hook;
}

void linecard_platform_report_hook_status(bool off_hook,
    struct linecard *linecard)
{
    if (off_hook == linecard->off_hook) {
        return;
    }

    linecard->off_hook = off_hook;
}
