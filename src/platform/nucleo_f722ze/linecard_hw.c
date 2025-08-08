// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#include "linecard/linecard.h"
#include "stm32f7xx_hal.h"


static void linecard_hw_thread_loop(void);
static void linecard_hw_thread_loop(void);
static void linecard_hw_thread(void *unused);


static TaskHandle_t linecard_hw_thread_task = NULL;
static StaticTask_t linecard_hw_thread_task_state = {};
static uint32_t linecard_hw_thread_stack[configMINIMAL_STACK_SIZE + 256];


void linecard_platform_init(struct linecard_hw *hw)
{
    size_t index = linecard_hw_get_index(hw);

    __GPIOA_CLK_ENABLE();
    __GPIOB_CLK_ENABLE();
    __GPIOC_CLK_ENABLE();
    __GPIOD_CLK_ENABLE();
    __GPIOE_CLK_ENABLE();
    __GPIOF_CLK_ENABLE();

    // not enough EXTI IRQs to handle this properly, just poll them in a thread
    assert(index <= 7);
    switch (index) {
    case 0:
        hw->hook_port = GPIOE;
        hw->hook_pin = GPIO_PIN_12;      // PE12     CN10-26
        break;
    case 1:
        hw->hook_port = GPIOC;
        hw->hook_pin = GPIO_PIN_1;       // PC1      CN11-36
        break;
    case 2:
        hw->hook_port = GPIOF;
        hw->hook_pin = GPIO_PIN_4;       // PF4      CN12-38
        break;
    case 3:
        hw->hook_port = GPIOD;
        hw->hook_pin = GPIO_PIN_6;       // PD6      CN9-4
        break;
    case 4:
        hw->hook_port = GPIOB;
        hw->hook_pin = GPIO_PIN_13;      // PB13     CN7-9
        break;
    case 5:
        hw->hook_port = GPIOD;
        hw->hook_pin = GPIO_PIN_15;      // PD15     CN7-18
        break;
    case 6:
        hw->hook_port = GPIOB;
        hw->hook_pin = GPIO_PIN_10;      // PB10     CN10-32
        break;
    case 7:
        hw->hook_port = GPIOF;
        hw->hook_pin = GPIO_PIN_14;      // PF14     CN10-8
        break;
    }

    HAL_GPIO_Init(hw->hook_port, &(GPIO_InitTypeDef) {
        .Pin = hw->hook_pin,
        .Mode = GPIO_MODE_INPUT,
        .Speed = GPIO_SPEED_MEDIUM,
        .Pull = GPIO_PULLDOWN,
    });

    if (index == 0) {
        static_assert(configMAX_PRIORITIES - 3 > 0);
        linecard_hw_thread_task = xTaskCreateStatic(
            linecard_hw_thread,
            "linecard_hw",
            ARRAY_LEN(linecard_hw_thread_stack),
            NULL,
            configMAX_PRIORITIES - 3,
            linecard_hw_thread_stack,
            &linecard_hw_thread_task_state
        );
    }
}

static void linecard_hw_thread_loop()
{
    for (size_t i = 0; i < N_LINE_CARDS; ++i) {
        struct linecard *linecard = &linecards[i];
        bool off_hook = HAL_GPIO_ReadPin(
            linecard->hw.hook_port, linecard->hw.hook_pin);
        linecard_platform_report_hook_status(off_hook, linecard);
    }
}

static void linecard_hw_thread(void *unused)
{
    UNUSED(unused);

    TickType_t prev_wake = xTaskGetTickCount();
    for (;;) {
        xTaskDelayUntil(&prev_wake, pdTICKS_TO_MS(100));
        linecard_hw_thread_loop();
    }
}
