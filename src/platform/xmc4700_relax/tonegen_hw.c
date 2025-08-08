// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#include "tonegen/tonegen.h"
#include "utils/macros.h"
#include "xmc_ccu4.h"
#include "xmc_gpio.h"
#include "xmc_scu.h"

#define TIMER_PRESCALER     XMC_CCU4_SLICE_PRESCALER_8
#define TIMER_PERIOD        255

// tone generator 0 IRQ
void CCU42_0_IRQHandler(void)
{
    XMC_CCU4_SLICE_ClearEvent(CCU42_CC43, XMC_CCU4_SLICE_IRQ_ID_PERIOD_MATCH);
    XMC_CCU4_SLICE_SetTimerCompareMatch(CCU42_CC43, tonegen_get_next(&tone_generators[0]));
    XMC_CCU4_EnableShadowTransfer(CCU42, XMC_CCU4_SHADOW_TRANSFER_SLICE_3);
}

// tone generator 1 IRQ
void CCU42_1_IRQHandler(void)
{
    XMC_CCU4_SLICE_ClearEvent(CCU42_CC42, XMC_CCU4_SLICE_IRQ_ID_PERIOD_MATCH);
    XMC_CCU4_SLICE_SetTimerCompareMatch(CCU42_CC42, tonegen_get_next(&tone_generators[1]));
    XMC_CCU4_EnableShadowTransfer(CCU42, XMC_CCU4_SHADOW_TRANSFER_SLICE_2);
}

void tonegen_platform_init()
{
    // init CCU42
    XMC_CCU4_Init(CCU42, XMC_CCU4_SLICE_MCMS_ACTION_TRANSFER_PR_CR);
    XMC_CCU4_StartPrescaler(CCU42);


    // init hardware for tone generator 0 (CCU42-CC43, IRQ 0, p3.11)
    XMC_GPIO_Init(XMC_GPIO_PORT3, 11, &(XMC_GPIO_CONFIG_t){
        .mode = P3_11_AF_CCU42_OUT3 | XMC_GPIO_MODE_OUTPUT_PUSH_PULL,
    });

    // init hardware for tone generator 1
    XMC_GPIO_Init(XMC_GPIO_PORT3, 12, &(XMC_GPIO_CONFIG_t){
        .mode = P3_12_AF_CCU42_OUT2 | XMC_GPIO_MODE_OUTPUT_PUSH_PULL,
    });

    // IRQ 0 will fire when timers reach period match
    NVIC_SetPriority(CCU42_0_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 8, 0));
    NVIC_EnableIRQ(CCU42_0_IRQn);

    NVIC_SetPriority(CCU42_1_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 8, 0));
    NVIC_EnableIRQ(CCU42_1_IRQn);

    XMC_CCU4_SLICE_CompareInit(CCU42_CC43, &(XMC_CCU4_SLICE_COMPARE_CONFIG_t){
        .timer_mode = XMC_CCU4_SLICE_TIMER_COUNT_MODE_EA,
        .monoshot = XMC_CCU4_SLICE_TIMER_REPEAT_MODE_REPEAT,
        .shadow_xfer_clear = false, // true?
        .dither_timer_period = false,
        .dither_duty_cycle = false,
        .prescaler_mode = XMC_CCU4_SLICE_PRESCALER_MODE_NORMAL,
        .mcm_enable = false,
        .prescaler_initval = TIMER_PRESCALER,
    });

    XMC_CCU4_SLICE_SetTimerPeriodMatch(CCU42_CC43, TIMER_PERIOD);
    XMC_CCU4_SLICE_SetTimerCompareMatch(CCU42_CC43, TIMER_PERIOD / 2);

    XMC_CCU4_SLICE_SetInterruptNode(CCU42_CC43, XMC_CCU4_SLICE_IRQ_ID_PERIOD_MATCH, XMC_CCU4_SLICE_SR_ID_0);
    XMC_CCU4_SLICE_EnableEvent(CCU42_CC43, XMC_CCU4_SLICE_IRQ_ID_PERIOD_MATCH);

    XMC_CCU4_EnableShadowTransfer(CCU42, XMC_CCU4_SHADOW_TRANSFER_SLICE_3);
    XMC_CCU4_EnableClock(CCU42, 3);
    XMC_CCU4_SLICE_StartTimer(CCU42_CC43);



    NVIC_SetPriority(CCU42_1_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 8, 0));
    NVIC_EnableIRQ(CCU42_1_IRQn);

    XMC_CCU4_SLICE_CompareInit(CCU42_CC42, &(XMC_CCU4_SLICE_COMPARE_CONFIG_t){
        .timer_mode = XMC_CCU4_SLICE_TIMER_COUNT_MODE_EA,
        .monoshot = XMC_CCU4_SLICE_TIMER_REPEAT_MODE_REPEAT,
        .shadow_xfer_clear = false, // true?
        .dither_timer_period = false,
        .dither_duty_cycle = false,
        .prescaler_mode = XMC_CCU4_SLICE_PRESCALER_MODE_NORMAL,
        .mcm_enable = false,
        .prescaler_initval = TIMER_PRESCALER,
    });

    XMC_CCU4_SLICE_SetTimerPeriodMatch(CCU42_CC42, TIMER_PERIOD);
    XMC_CCU4_SLICE_SetTimerCompareMatch(CCU42_CC42, TIMER_PERIOD / 2);

    XMC_CCU4_SLICE_SetInterruptNode(CCU42_CC42, XMC_CCU4_SLICE_IRQ_ID_PERIOD_MATCH, XMC_CCU4_SLICE_SR_ID_0);
    XMC_CCU4_SLICE_EnableEvent(CCU42_CC42, XMC_CCU4_SLICE_IRQ_ID_PERIOD_MATCH);

    XMC_CCU4_EnableShadowTransfer(CCU42, XMC_CCU4_SHADOW_TRANSFER_SLICE_2);
    XMC_CCU4_EnableClock(CCU42, 2);
    XMC_CCU4_SLICE_StartTimer(CCU42_CC42);
}

uint32_t tonegen_platform_get_clock_frequency()
{
    static unsigned memo = 0;
    if (memo == 0) {
        memo = XMC_SCU_CLOCK_GetCcuClockFrequency() / (1u << TIMER_PRESCALER) / (TIMER_PERIOD + 1);
    }
    return memo;
}

void tonegen_platform_set_tone(struct tone_generator *tg)
{
    /* do nothing, tones are updated via interrupt stream */
    UNUSED(tg);
}
