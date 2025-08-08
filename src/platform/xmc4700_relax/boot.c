// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#include "platform/platform.h"
#include "SEGGER_RTT.h"
#include "xmc_gpio.h"
#include "xmc_dma.h"
#include "xmc_ccu4.h"
#include "xmc_scu.h"
#include "xmc_eru.h"
#include "xmc_usic.h"

void platform_boot()
{
    /* PLL config based on page 515 of reference manual */
    static XMC_SCU_CLOCK_CONFIG_t clock_config = {
        .syspll_config = {
            .clksrc = XMC_SCU_CLOCK_SYSPLLCLKSRC_OSCHP, /* fOHP */
            .mode = XMC_SCU_CLOCK_SYSPLL_MODE_NORMAL, /* Normal mode */
            .p_div = 2,
            .n_div = 48,
            .k_div = 2, /* K2 divider */
        },
        .fsys_clksrc = XMC_SCU_CLOCK_SYSCLKSRC_PLL, /* fPLL */
        .fstdby_clksrc = XMC_SCU_HIB_STDBYCLKSRC_OSCULP, /* fULP */
        .calibration_mode = XMC_SCU_CLOCK_FOFI_CALIBRATION_MODE_FACTORY,
        .enable_oschp = true, /* Enable external high precision oscillator */
        .enable_osculp = true, /* Enable external ultra low power oscillator */
        .fsys_clkdiv = 1,
        .fcpu_clkdiv = 1,
        .fccu_clkdiv = 1,
        .fperipheral_clkdiv = 1,
    };
    XMC_SCU_CLOCK_Init(&clock_config);

    XMC_ERU_Enable(XMC_ERU0);

    SEGGER_RTT_ConfigUpBuffer(0, NULL, NULL, 0, SEGGER_RTT_MODE_BLOCK_IF_FIFO_FULL);
}
