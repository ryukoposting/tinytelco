#include "tonegen/tonegen.h"
#include "stm32f7_ext.h"
#include "stm32f7xx_hal.h"
#include "stm32f7xx_ll_dma.h"
#include "stm32f7xx_ll_tim.h"
#include <assert.h>


// #define TIMER_PRESCALER     2
#define TIMER_PRESCALER     4
#define TIMER_PERIOD        255

#if N_TONE_GENERATORS > 3 || N_TONE_GENERATORS < 1
#error Platform nucleo_f722ze only supports 3 tone generators.
#endif


static TIM_HandleTypeDef tonegen_hw_timer = {
    .Instance = TIM4,
    .Init = {
        .Prescaler = TIMER_PRESCALER,
        .CounterMode = TIM_COUNTERMODE_UP,
        .Period = TIMER_PERIOD,
    },
};


static void dma_init(size_t i)
{
    static unsigned guard = (1 << N_TONE_GENERATORS) - 1;
    if (i >= N_TONE_GENERATORS || !(guard & (1u << i))) {
        return;
    }

    guard &= ~(1u << i);

    for (size_t j = 0; j < SINE_DMA_BUF_LEN; j++) {
        tone_generators[i].hw.dma_buf_0[j] = 100;
    }

    for (size_t j = 0; j < SINE_DMA_BUF_LEN; j++) {
        tone_generators[i].hw.dma_buf_1[j] = 200;
    }

    uint32_t const tim_channel = tone_generators[i].hw.timer_channel;
    uint32_t const stream = tone_generators[i].hw.dma_stream;
    uint32_t const channel = tone_generators[i].hw.dma_channel;

    /* manually invoke low-level DMA functions instead of calling HAL_PWM
      functions. This is necessary because ST's PWM HAL doesn't support
      double-buffering mode */

    LL_DMA_DisableStream(DMA1, stream);

    uint32_t ccr_addr = (uint32_t)&tonegen_hw_timer.Instance->CCR1;
    ccr_addr += tim_channel;

    LL_DMA_SetDataLength(DMA1, stream, SINE_DMA_BUF_LEN);

    LL_DMA_SetChannelSelection(DMA1, stream, channel);

    LL_DMA_SetStreamPriorityLevel(DMA1, stream, LL_DMA_PRIORITY_MEDIUM);

    LL_DMA_DisableFifoMode(DMA1, stream);

    LL_DMA_SetDataTransferDirection(DMA1, stream, LL_DMA_DIRECTION_MEMORY_TO_PERIPH);
    LL_DMA_SetMemory1Address(DMA1, stream, (uint32_t)tone_generators[i].hw.dma_buf_1);
    LL_DMA_ConfigAddresses(DMA1, stream,
        (uint32_t)tone_generators[i].hw.dma_buf_0,
        ccr_addr,
        LL_DMA_GetDataTransferDirection(DMA1, stream));

    LL_DMA_SetPeriphIncMode(DMA1, stream, LL_DMA_PERIPH_NOINCREMENT);
    LL_DMA_SetMemoryIncMode(DMA1, stream, LL_DMA_MEMORY_INCREMENT);

    LL_DMA_SetMemoryBurstxfer(DMA1, stream, LL_DMA_MBURST_SINGLE);
    LL_DMA_SetPeriphBurstxfer(DMA1, stream, LL_DMA_PBURST_SINGLE);
    LL_DMA_SetMode(DMA1, stream, LL_DMA_MODE_NORMAL);
    LL_DMA_SetPeriphSize(DMA1, stream, LL_DMA_PDATAALIGN_WORD);
    LL_DMA_SetMemorySize(DMA1, stream, LL_DMA_MDATAALIGN_WORD);

    LL_DMA_EnableDoubleBufferMode(DMA1, stream);

    LL_DMA_DisableIT_TE(DMA1, stream);
    LL_DMA_EnableIT_HT(DMA1, stream);
    LL_DMA_DisableIT_TC(DMA1, stream);
    LL_DMA_DisableIT_DME(DMA1, stream);
    LL_DMA_DisableIT_FE(DMA1, stream);
}

static void prepare_next_buffer(struct tone_generator *tg)
{
    if (LL_DMA_GetCurrentTargetMem(DMA1, tg->hw.dma_stream) == LL_DMA_CURRENTTARGETMEM0) {
        for (size_t i = 0; i < SINE_DMA_BUF_LEN; ++i) {
            tg->hw.dma_buf_1[i] = tonegen_get_next(tg);
        }
    } else {
        for (size_t i = 0; i < SINE_DMA_BUF_LEN; ++i) {
            tg->hw.dma_buf_0[i] = tonegen_get_next(tg);
        }
    }
}

void DMA1_Stream0_IRQHandler(void)
{
    HAL_NVIC_ClearPendingIRQ(DMA1_Stream0_IRQn);
    HAL_NVIC_ClearPendingIRQ(DMA1_Stream3_IRQn);
    HAL_NVIC_ClearPendingIRQ(DMA1_Stream7_IRQn);
    if (LL_DMA_IsActiveFlag_TE0(DMA1)) {
        LL_DMA_ClearFlag_TE0(DMA1);
    }
    if (LL_DMA_IsActiveFlag_HT0(DMA1)) {
        LL_DMA_ClearFlag_HT0(DMA1);
        for (size_t i = 0; i < N_TONE_GENERATORS; ++i) {
            prepare_next_buffer(&tone_generators[i]);
        }
    }
}

void tonegen_platform_init()
{
    tone_generators[0].hw.timer_channel = TIM_CHANNEL_1;
    tone_generators[0].hw.dma_stream = LL_DMA_STREAM_0;
    tone_generators[0].hw.dma_channel = LL_DMA_CHANNEL_2;

#if N_TONE_GENERATORS >= 2
    tone_generators[1].hw.timer_channel = TIM_CHANNEL_2;
    tone_generators[1].hw.dma_stream = LL_DMA_STREAM_3;
    tone_generators[1].hw.dma_channel = LL_DMA_CHANNEL_2;
#endif

#if N_TONE_GENERATORS >= 3
    tone_generators[2].hw.timer_channel = TIM_CHANNEL_3;
    tone_generators[2].hw.dma_stream = LL_DMA_STREAM_7;
    tone_generators[2].hw.dma_channel = LL_DMA_CHANNEL_2;
#endif

    __TIM4_CLK_ENABLE();
    __GPIOD_CLK_ENABLE();

    HAL_StatusTypeDef status;

    HAL_GPIO_Init(GPIOD, &(GPIO_InitTypeDef){
        .Pin = GPIO_PIN_12,
        .Mode = GPIO_MODE_AF_PP,
        .Pull = GPIO_NOPULL,
        .Speed = GPIO_SPEED_FREQ_LOW,
        .Alternate = GPIO_AF2_TIM4,
    });

#if N_TONE_GENERATORS >= 2
    HAL_GPIO_Init(GPIOD, &(GPIO_InitTypeDef){
        .Pin = GPIO_PIN_13,
        .Mode = GPIO_MODE_AF_PP,
        .Pull = GPIO_NOPULL,
        .Speed = GPIO_SPEED_FREQ_LOW,
        .Alternate = GPIO_AF2_TIM4,
    });
#endif

#if N_TONE_GENERATORS >= 3
    HAL_GPIO_Init(GPIOD, &(GPIO_InitTypeDef){
        .Pin = GPIO_PIN_14,
        .Mode = GPIO_MODE_AF_PP,
        .Pull = GPIO_NOPULL,
        .Speed = GPIO_SPEED_FREQ_LOW,
        .Alternate = GPIO_AF2_TIM4,
    });
#endif

    status = HAL_TIM_PWM_Init(&tonegen_hw_timer);
    assert(status == HAL_OK);

    TIM_OC_InitTypeDef const chan_cfg = {
        .OCMode = TIM_OCMODE_PWM1,
        .OCIdleState = TIM_OCIDLESTATE_RESET,
        .Pulse = (TIMER_PERIOD + 1) / 2, // Initial pulse width
        .OCPolarity = TIM_OCPOLARITY_HIGH,
        .OCFastMode = TIM_OCFAST_ENABLE,
    };

    for (size_t i = 0; i < N_TONE_GENERATORS; i++) {
        status = HAL_TIM_PWM_ConfigChannel(&tonegen_hw_timer, &chan_cfg,
            tone_generators[i].hw.timer_channel);
        assert(status == HAL_OK);
    }

    HAL_NVIC_SetPriority(DMA1_Stream0_IRQn, 8, 0);
    HAL_NVIC_EnableIRQ(DMA1_Stream0_IRQn);

    for (size_t i = 0; i < N_TONE_GENERATORS; ++i) {
        dma_init(i);
    }

    for (size_t i = 0; i < N_TONE_GENERATORS; ++i) {
        LL_DMA_EnableStream(DMA1, tone_generators[i].hw.dma_stream);

        switch (i) {
        case 0: __HAL_TIM_ENABLE_DMA(&tonegen_hw_timer, TIM_DMA_CC1); break;
        case 1: __HAL_TIM_ENABLE_DMA(&tonegen_hw_timer, TIM_DMA_CC2); break;
        case 2: __HAL_TIM_ENABLE_DMA(&tonegen_hw_timer, TIM_DMA_CC3); break;
        }

        TIM_CCxChannelCmd(tonegen_hw_timer.Instance, tone_generators[i].hw.timer_channel, TIM_CCx_ENABLE);
    }

    LL_TIM_EnableCounter(tonegen_hw_timer.Instance);

    uint32_t freq = tonegen_platform_get_clock_frequency();
    // assert(freq == 140625);
    assert(freq == 84375);
}

uint32_t tonegen_platform_get_clock_frequency()
{
    static uint32_t memo = 0;
    if (memo == 0) {
        memo = stm32f7_get_timclk(TIM4) / (TIMER_PRESCALER + 1) / (TIMER_PERIOD + 1);
    }
    return memo;
}
// uint32_t tonegen_platform_get_clock_frequency()
// {
//     static uint32_t memo = 0;
//     if (memo == 0) {
//         memo = HAL_RCC_GetPCLK1Freq() * 2 / (TIMER_PRESCALER + 1) / (TIMER_PERIOD + 1);
//     }
//     return memo;
// }

void tonegen_platform_set_tone(struct tone_generator *tg)
{
    UNUSED(tg);
}
