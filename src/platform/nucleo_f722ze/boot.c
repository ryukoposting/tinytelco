// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#include "platform/platform.h"
#include "stm32f7_ext.h"
#include "utils/macros.h"
#include "utils/os.h"
#include "SEGGER_RTT.h"
#include "stm32f7xx_hal.h"
#include <stdio.h>

// iwdt's clock is roughly 32 kHz
// 32 kHz / 256 / 512 = 4 seconds
static IWDG_HandleTypeDef wdt = {
    .Instance = IWDG,
    .Init = {
        .Prescaler = IWDG_PRESCALER_256,
        .Reload = 512,
        .Window = IWDG_WINDOW_DISABLE,
    }
};

static StackType_t wdt_thread_stack[configMINIMAL_STACK_SIZE*2];
static StaticTask_t wdt_thread_task;


static void wdt_thread(void *unused)
{
    UNUSED(unused);

    while (1) {
        HAL_IWDG_Refresh(&wdt);
        fprintf(stderr, "WDT fed\n");
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}

void platform_boot()
{
    SCB_EnableICache();
    SCB_EnableDCache();

    HAL_StatusTypeDef status = HAL_Init();
    while (status != HAL_OK);

    // TODO: Nucleo-specific configuration, uses STLink clock
    status = HAL_RCC_OscConfig(&(RCC_OscInitTypeDef){
        .OscillatorType = RCC_OSCILLATORTYPE_HSE,
        .HSEState = RCC_HSE_BYPASS,
        .HSIState = RCC_HSI_OFF,
        .PLL = {
            .PLLState = RCC_PLL_ON,
            .PLLSource = RCC_PLLSOURCE_HSE,
            .PLLM = 8,
            .PLLN = 432,
            .PLLP = RCC_PLLP_DIV2,
            .PLLQ = 9,
        }
    });
    while (status != HAL_OK);

    status = HAL_PWREx_EnableOverDrive();
    while (status != HAL_OK);

    status = HAL_RCC_ClockConfig(&(RCC_ClkInitTypeDef){
        .ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2,
        .SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK,
        .AHBCLKDivider = RCC_SYSCLK_DIV1,
        .APB1CLKDivider = RCC_HCLK_DIV4,
        .APB2CLKDivider = RCC_HCLK_DIV4
    }, FLASH_LATENCY_7);
    while (status != HAL_OK);

    __HAL_RCC_DMA1_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();

    SEGGER_RTT_ConfigUpBuffer(0, NULL, NULL, 0, SEGGER_RTT_MODE_BLOCK_IF_FIFO_FULL);
}

void platform_start_wdt()
{
    HAL_IWDG_Init(&wdt);

    xTaskCreateStatic(
        wdt_thread,
        "wdt",
        ARRAY_LEN(wdt_thread_stack),
        NULL,
        configMAX_PRIORITIES - 1,
        wdt_thread_stack,
        &wdt_thread_task
    );
}

void vApplicationIdleHook( void )
{

}

void SysTick_Handler(void)
{
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        xPortSysTickHandler();
    }
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char * pcTaskName)
{
    fprintf(stderr, "Stack overflow in task %s (%p)\n",
        pcTaskName ? pcTaskName : "?",
        xTask);
    exit(-1);
}

// Quoting datasheet:
// When TIMPRE bit of the RCC_DCKCFGR1 register is reset, if APBx prescaler is 1,
//    then TIMxCLK = PCLKx, otherwise TIMxCLK = 2x PCLKx.
// When TIMPRE bit in the RCC_DCKCFGR1 register is set, if APBx prescaler is 1,2
//    or 4, then TIMxCLK = HCLK, otherwise TIMxCLK = 4x PCLKx.
static uint32_t stm32f7_get_timclk1()
{
    uint32_t ppre1 = RCC->CFGR & RCC_CFGR_PPRE1_Msk;
    if (RCC->DCKCFGR1 & RCC_DCKCFGR1_TIMPRE) {
        if (ppre1 <= RCC_CFGR_PPRE1_DIV4) {
            return HAL_RCC_GetHCLKFreq();
        } else {
            return HAL_RCC_GetPCLK1Freq() * 4;
        }
    } else if (ppre1 == RCC_CFGR_PPRE1_DIV1) {
        return HAL_RCC_GetPCLK1Freq();
    } else {
        return HAL_RCC_GetPCLK1Freq() * 2;
    }
}

static uint32_t stm32f7_get_timclk2()
{
    uint32_t ppre2 = RCC->CFGR & RCC_CFGR_PPRE2_Msk;
    if (RCC->DCKCFGR1 & RCC_DCKCFGR1_TIMPRE) {
        if (ppre2 <= RCC_CFGR_PPRE2_DIV4) {
            return HAL_RCC_GetHCLKFreq();
        } else {
            return HAL_RCC_GetPCLK2Freq() * 4;
        }
    } else if (ppre2 == RCC_CFGR_PPRE2_DIV1) {
        return HAL_RCC_GetPCLK2Freq();
    } else {
        return HAL_RCC_GetPCLK2Freq() * 2;
    }
}

uint32_t stm32f7_get_timclk(TIM_TypeDef const *tim)
{
    if (tim == TIM1 || tim == TIM8 || tim == TIM9
        || tim == TIM10 || tim == TIM11) {
        return stm32f7_get_timclk2();
    } else {
        return stm32f7_get_timclk1();
    }
}

uint32_t stm32f7_get_adcclk()
{
    return HAL_RCC_GetPCLK2Freq();
}

