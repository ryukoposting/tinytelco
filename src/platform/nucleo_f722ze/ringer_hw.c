// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#include "ringer/ringer.h"
#include "linecard/linecard.h"
#include "utils/macros.h"
#include "stm32f7_ext.h"
#include "stm32f7xx_hal.h"
#include "stm32f7xx_ll_gpio.h"
#include "stm32f7xx_ll_tim.h"
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>


#define RINGER_FAST_DIVIDER                 1
#define RINGER_FAST_PRESCALER               5399
#define RINGER_FAST_PERIOD                  999
#define RINGER_FAST_PULSE                   ((RINGER_FAST_PERIOD + 1) / 2)

#define RINGER_SLOW_DIVIDER                 4
#define RINGER_SLOW_PRESCALER               53999
#define RINGER_SLOW_PERIOD                  9999
#define RINGER_SLOW_PULSE                   ((RINGER_SLOW_PERIOD + 1) / 5)

#if RINGER_FAST_DIVIDER == 1
#define RINGER_FAST_CLOCKDIVISION TIM_CLOCKDIVISION_DIV1
#elif RINGER_FAST_DIVIDER == 2
#define RINGER_FAST_CLOCKDIVISION TIM_CLOCKDIVISION_DIV2
#elif RINGER_FAST_DIVIDER == 4
#define RINGER_FAST_CLOCKDIVISION TIM_CLOCKDIVISION_DIV4
#else
#error Invalid RINGER_FAST_DIVIDER
#endif

#if RINGER_SLOW_DIVIDER == 1
#define RINGER_SLOW_CLOCKDIVISION TIM_CLOCKDIVISION_DIV1
#elif RINGER_SLOW_DIVIDER == 2
#define RINGER_SLOW_CLOCKDIVISION TIM_CLOCKDIVISION_DIV2
#elif RINGER_SLOW_DIVIDER == 4
#define RINGER_SLOW_CLOCKDIVISION TIM_CLOCKDIVISION_DIV4
#else
#error Invalid RINGER_FAST_DIVIDER
#endif


static TIM_HandleTypeDef ringer_timers_fast[2] = {
    {
        .Instance = TIM5,
        .Init = {
            .Prescaler = RINGER_FAST_PRESCALER,
            .Period = RINGER_FAST_PERIOD,
            .ClockDivision = RINGER_FAST_CLOCKDIVISION,
        }
    },
    {
        .Instance = TIM3,
        .Init = {
            .Prescaler = RINGER_FAST_PRESCALER,
            .Period = RINGER_FAST_PERIOD,
            .ClockDivision = RINGER_FAST_CLOCKDIVISION,
        }
    }
};

static TIM_HandleTypeDef ringer_timer_slow = {
    .Instance = TIM2,
    .Init = {
        .Prescaler = RINGER_SLOW_PRESCALER,
        .Period = RINGER_SLOW_PERIOD,
        .ClockDivision = RINGER_SLOW_CLOCKDIVISION,
    }
};


void ringer_platform_start_ring(struct ringer_hw *hw)
{
    LL_GPIO_SetOutputPin(hw->en_port, hw->en_pin);
    LL_GPIO_SetPinMode(hw->fr_port, hw->fr_pin, LL_GPIO_MODE_ALTERNATE);
}

void ringer_platform_stop_ring(struct ringer_hw *hw)
{
    LL_GPIO_ResetOutputPin(hw->en_port, hw->en_pin);
    LL_GPIO_SetPinMode(hw->fr_port, hw->fr_pin, LL_GPIO_MODE_INPUT);
}

static void ringer_config_slow_timer(TIM_HandleTypeDef *timer)
{
    HAL_StatusTypeDef status;
    status = HAL_TIM_PWM_Init(timer);
    assert(status == HAL_OK);

    status = HAL_TIM_PWM_ConfigChannel(timer, &(TIM_OC_InitTypeDef) {
        .OCMode = TIM_OCMODE_PWM1,
        .OCPolarity = TIM_OCPOLARITY_HIGH,
        .Pulse = RINGER_SLOW_PULSE,
    }, TIM_CHANNEL_1);
    assert(status == HAL_OK);

    status = HAL_TIMEx_MasterConfigSynchronization(timer, &(TIM_MasterConfigTypeDef) {
        .MasterOutputTrigger = TIM_TRGO_OC1REF,
        .MasterSlaveMode = TIM_MASTERSLAVEMODE_ENABLE,
    });
    assert(status == HAL_OK);
}

static void ringer_config_fast_timer(TIM_HandleTypeDef *timer)
{
    HAL_StatusTypeDef status;
    status = HAL_TIM_PWM_Init(timer);
    assert(status == HAL_OK);

    uint32_t const trigger =
        timer->Instance == TIM3 ? TIM_TS_ITR1 :
        timer->Instance == TIM5 ? TIM_TS_ITR0 :
        0;
    assert(timer->Instance == TIM3 || timer->Instance == TIM5);

    status = HAL_TIM_SlaveConfigSynchronization(timer, &(TIM_SlaveConfigTypeDef) {
        .SlaveMode = TIM_SLAVEMODE_GATED,
        .InputTrigger = trigger,
        .TriggerPolarity = TIM_TRIGGERPOLARITY_NONINVERTED,
        .TriggerFilter = 0,
    });
    assert(status == HAL_OK);
}

static void ringer_config_fast_channel(TIM_HandleTypeDef *timer,
    struct ringer_hw *hw, uint32_t alt_func)
{
    HAL_StatusTypeDef status;
    status = HAL_TIM_PWM_ConfigChannel(timer, &(TIM_OC_InitTypeDef) {
        .OCMode = TIM_OCMODE_PWM1,
        .OCPolarity = TIM_OCPOLARITY_HIGH,
        .Pulse = RINGER_FAST_PULSE,
    }, hw->tim_chn);
    assert(status == HAL_OK);

    // init f/r pin
    LL_GPIO_SetPinSpeed(hw->fr_port, hw->fr_pin, LL_GPIO_SPEED_FREQ_LOW);
    LL_GPIO_SetPinOutputType(hw->fr_port, hw->fr_pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinPull(hw->fr_port, hw->fr_pin, LL_GPIO_PULL_NO);
    if (hw->fr_pin < LL_GPIO_PIN_8) {
        LL_GPIO_SetAFPin_0_7(hw->fr_port, hw->fr_pin, alt_func);
    } else {
        static_assert(LL_GPIO_PIN_9 > LL_GPIO_PIN_8);
        LL_GPIO_SetAFPin_8_15(hw->fr_port, hw->fr_pin, alt_func);
    }
    LL_GPIO_SetPinMode(hw->fr_port, hw->fr_pin, LL_GPIO_MODE_INPUT);

    // init en pin
    LL_GPIO_SetPinSpeed(hw->en_port, hw->en_pin, LL_GPIO_SPEED_FREQ_LOW);
    LL_GPIO_SetPinOutputType(hw->en_port, hw->en_pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinPull(hw->en_port, hw->en_pin, LL_GPIO_PULL_NO);
    LL_GPIO_SetOutputPin(hw->en_port, hw->en_pin);
    LL_GPIO_SetPinMode(hw->en_port, hw->en_pin, LL_GPIO_MODE_OUTPUT);
}

void ringer_platform_init(struct ringer_hw *hw)
{
    static_assert(N_RINGERS == 8);
    static_assert(!MULTIPLEXED_RINGER);

    HAL_StatusTypeDef status;

    size_t index = ringer_hw_get_linecard_index(hw);
    switch (index) {
    // TIM5
    case 0:
        hw->fr_port = GPIOA;
        hw->fr_pin = LL_GPIO_PIN_0;
        hw->tim_chn = TIM_CHANNEL_1;  // PA0(AF2) => TIM5_CH1     CN10-29
        hw->en_port = GPIOE;
        hw->en_pin = LL_GPIO_PIN_14;  // PE14 => EN               CN10-28
        break;
    case 1:
        hw->fr_port = GPIOA;
        hw->fr_pin = LL_GPIO_PIN_1;
        hw->tim_chn = TIM_CHANNEL_2;  // PA1(AF2) => TIM5_CH2     CN11-30
        hw->en_port = GPIOA;
        hw->en_pin = LL_GPIO_PIN_4;   // PA4 => EN                CN11-32
        break;
    case 2:
        hw->fr_port = GPIOA;
        hw->fr_pin = LL_GPIO_PIN_2;
        hw->tim_chn = TIM_CHANNEL_3;  // PA2(AF2) => TIM5_CH3     CN12-35
        hw->en_port = GPIOF;
        hw->en_pin = LL_GPIO_PIN_5;   // PF5 => EN                CN12-36
        break;
    case 3:
        hw->fr_port = GPIOA;
        hw->fr_pin = LL_GPIO_PIN_3;
        hw->tim_chn = TIM_CHANNEL_4;  // PA3(AF2) => TIM5_CH4     CN9-1
        hw->en_port = GPIOD;
        hw->en_pin = LL_GPIO_PIN_7;   // PD7 => EN                CN9-2
        break;

    // TIM3
    case 4:
        hw->fr_port = GPIOA;
        hw->fr_pin = LL_GPIO_PIN_6;
        hw->tim_chn = TIM_CHANNEL_1;  // PA6(AF2) => TIM3_CH1     CN7-12
        hw->en_port = GPIOC;
        hw->en_pin = LL_GPIO_PIN_7;   // PC7 => EN                CN7-11
        break;
    case 5:
        hw->fr_port = GPIOA;
        hw->fr_pin = LL_GPIO_PIN_7;
        hw->tim_chn = TIM_CHANNEL_2;  // PA7(AF2) => TIM3_CH2     CN7-14
        hw->en_port = GPIOB;
        hw->en_pin = LL_GPIO_PIN_5;   // PB5 => EN                CN7-13
        break;
    case 6:
        hw->fr_port = GPIOB;
        hw->fr_pin = LL_GPIO_PIN_0;
        hw->tim_chn = TIM_CHANNEL_3;  // PB0(AF2) => TIM3_CH3     CN10-31
        hw->en_port = GPIOE;
        hw->en_pin = LL_GPIO_PIN_15;  // PE15 => EN               CN10-30
        break;
    case 7:
        hw->fr_port = GPIOB;
        hw->fr_pin = LL_GPIO_PIN_1;
        hw->tim_chn = TIM_CHANNEL_4;  // PB1(AF2) => TIM3_CH4     CN10-7
        hw->en_port = GPIOE;
        hw->en_pin = LL_GPIO_PIN_11;  // PE11 => EN               CN10-6
        break;
    }

    // on first invocation, boot the base timer stuff
    if (index == 0) {
        __GPIOA_CLK_ENABLE();
        __GPIOB_CLK_ENABLE();
        __GPIOD_CLK_ENABLE();
        __GPIOE_CLK_ENABLE();
        __GPIOF_CLK_ENABLE();
        __TIM2_CLK_ENABLE();
        __TIM3_CLK_ENABLE();
        __TIM5_CLK_ENABLE();

        ringer_config_slow_timer(&ringer_timer_slow);
        for (size_t ti = 0; ti < ARRAY_LEN(ringer_timers_fast); ++ti) {
            TIM_HandleTypeDef *timer = &ringer_timers_fast[ti];
            ringer_config_fast_timer(timer);
        }

        status = HAL_TIM_PWM_Start(&ringer_timer_slow, TIM_CHANNEL_1);
        assert(status == HAL_OK);

        // debug: low-speed timer
        LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_5, LL_GPIO_SPEED_FREQ_LOW);
        LL_GPIO_SetPinOutputType(GPIOA, LL_GPIO_PIN_5, LL_GPIO_OUTPUT_PUSHPULL);
        LL_GPIO_SetPinPull(GPIOA, LL_GPIO_PIN_5, LL_GPIO_PULL_NO);
        LL_GPIO_SetAFPin_0_7(GPIOA, LL_GPIO_PIN_5, LL_GPIO_AF_1);
        LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_5, LL_GPIO_MODE_ALTERNATE);
    }

    TIM_HandleTypeDef *timer = &ringer_timers_fast[index / 4];
    ringer_config_fast_channel(timer, hw, LL_GPIO_AF_2);
    status = HAL_TIM_PWM_Start(timer, hw->tim_chn);
    assert(status == HAL_OK);
}
