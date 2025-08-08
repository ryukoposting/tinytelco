// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>

void XMC_AssertHandler(const char *const msg, const char *const file, uint32_t line)
{
    fprintf(stderr, "XMC ASSERT FAIL: %s:%"PRIu32": %s\n", file, line, msg);
    while (1) {
        __asm("BKPT #0");
    }
}
