#include "dtmf/dtmf.h"
#include "utils/macros.h"
#include "utils/os.h"
#include "stm32f7_ext.h"
#include "stm32f7xx_hal.h"
#include "stm32f7xx_ll_tim.h"
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <inttypes.h>
#include <string.h>
#include <limits.h>
#include "arm_acle.h"

/* configure conversion timer */
#define DTMF_TIMER_PERIOD           39999

// #define DTMF_TIMER_PRESCALER        2699
// #define DTMF_TIMER_PRESCALER        1079

#define DTMF_TIMER_PRESCALER        539                 // 5 Hz
// #define DTMF_TIMER_PRESCALER        269                 // 10 Hz
// #define DTMF_TIMER_PRESCALER        215
// #define DTMF_TIMER_PRESCALER        107

/* configure ADCs */
#define N_ADC_SAMPLE_CYCLES         480
#define ADC_BITS                    12
#define ADC_PRESCALER               8


#if N_ADC_SAMPLE_CYCLES == 3
#define ADC_SAMPLETIME              ADC_SAMPLETIME_3CYCLES
#elif N_ADC_SAMPLE_CYCLES == 15
#define ADC_SAMPLETIME              ADC_SAMPLETIME_15CYCLES
#elif N_ADC_SAMPLE_CYCLES == 28
#define ADC_SAMPLETIME              ADC_SAMPLETIME_28CYCLES
#elif N_ADC_SAMPLE_CYCLES == 56
#define ADC_SAMPLETIME              ADC_SAMPLETIME_56CYCLES
#elif N_ADC_SAMPLE_CYCLES == 84
#define ADC_SAMPLETIME              ADC_SAMPLETIME_84CYCLES
#elif N_ADC_SAMPLE_CYCLES == 112
#define ADC_SAMPLETIME              ADC_SAMPLETIME_112CYCLES
#elif N_ADC_SAMPLE_CYCLES == 144
#define ADC_SAMPLETIME              ADC_SAMPLETIME_144CYCLES
#elif N_ADC_SAMPLE_CYCLES == 480
#define ADC_SAMPLETIME              ADC_SAMPLETIME_480CYCLES
#else
#error Invalid N_ADC_SAMPLE_CYCLES
#endif


#if ADC_BITS == 12
#define ADC_RESOLUTION              ADC_RESOLUTION_12B
#define N_ADC_CONVERSION_CYCLES     12
#elif ADC_BITS == 10
#define ADC_RESOLUTION              ADC_RESOLUTION_10B
#define N_ADC_CONVERSION_CYCLES     10
#elif ADC_BITS == 8
#define ADC_RESOLUTION              ADC_RESOLUTION_8B
#define N_ADC_CONVERSION_CYCLES     8
#elif ADC_BITS == 6
#define ADC_RESOLUTION              ADC_RESOLUTION_6B
#define N_ADC_CONVERSION_CYCLES     6
#else
#error Invalid ADC_BITS
#endif

#if ADC_PRESCALER == 1
#define ADC_CLOCKPRESCALER          ADC_CLOCKPRESCALER_PCLK_DIV1
#elif ADC_PRESCALER == 2
#define ADC_CLOCKPRESCALER          ADC_CLOCKPRESCALER_PCLK_DIV2
#elif ADC_PRESCALER == 4
#define ADC_CLOCKPRESCALER          ADC_CLOCKPRESCALER_PCLK_DIV4
#elif ADC_PRESCALER == 6
#define ADC_CLOCKPRESCALER          ADC_CLOCKPRESCALER_PCLK_DIV6
#elif ADC_PRESCALER == 8
#define ADC_CLOCKPRESCALER          ADC_CLOCKPRESCALER_PCLK_DIV8
#else
#error Invalid ADC_PRESCALER
#endif

#if N_ADC_SAMPLES == N_DTMF_SAMPLES
#define ADC_SAMPLE_DIRECT   1
#elif N_ADC_SAMPLES == (N_DTMF_SAMPLES + (N_DTMF_SAMPLES / 2))
#define ADC_SAMPLE_3_2      1
#else
#error Invalid N_ADC_SAMPLES ratio
#endif

#define ADC_VALUE_RANGE             (1u << ADC_BITS)


enum task_notifications {
    START_CONVERSION,
    CONVERSION_DONE,
};


static TaskHandle_t dtmf_hw_thread_task = NULL;
static StaticTask_t dtmf_hw_thread_task_state;
static uint32_t dtmf_hw_thread_stack[configMINIMAL_STACK_SIZE + 256];
static TIM_HandleTypeDef dtmf_hw_timer = {
    .Instance = TIM1,
    .Init = {
        .Prescaler = DTMF_TIMER_PRESCALER,
        .CounterMode = TIM_COUNTERMODE_UP,
        .Period = DTMF_TIMER_PERIOD,
    },
};


static void dtmf_hw_thread(void *unused);
static void dtmf_hw_run_conversion(struct dtmf_decoder_hw *hw);
static void dtmf_hw_process_conversion(int n, struct dtmf_decoder_hw *hw);
static void dtmf_hw_reset_after_conversion(struct dtmf_decoder_hw *hw);
static void dtmf_hw_thread_loop();
static void dtmf_hw_thread(void *unused);
static void dtmf_init_hw_common(struct dtmf_decoder_hw *hw);
static void dtmf_init_decoder_0(struct dtmf_decoder_hw *hw);
#if N_DTMF_DECODERS >= 2
static void dtmf_init_decoder_1(struct dtmf_decoder_hw *hw);
#endif


void DMA2_Stream0_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&dtmf_decoders[0].hw.dma);
}

void DMA2_Stream3_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&dtmf_decoders[1].hw.dma);
}

void TIM1_CC_IRQHandler(void)
{
    if (LL_TIM_IsActiveFlag_CC1(dtmf_hw_timer.Instance)) {
        LL_TIM_ClearFlag_CC1(dtmf_hw_timer.Instance);
        if (!dtmf_hw_thread_task) {
            return;
        }

        xTaskNotifyIndexedFromISR(dtmf_hw_thread_task,
            START_CONVERSION, 1, eSetValueWithOverwrite, NULL);
    }
}

// void ADC_IRQHandler(void)
// {
//     assert(current_conversion != NULL);
//     HAL_ADC_IRQHandler(&current_conversion->adc);
// }

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    assert(hadc->Instance == ADC1 || hadc->Instance == ADC2);

    HAL_StatusTypeDef status;
    status = HAL_ADC_Stop_DMA(hadc);
    assert(status == HAL_OK);

    for (size_t i = 0; i < N_DTMF_DECODERS; ++i) {
        if (hadc == &dtmf_decoders[i].hw.adc) {
            xTaskNotifyIndexedFromISR(dtmf_hw_thread_task,
                CONVERSION_DONE, (1u << i), eSetBits, NULL);
        }
    }
}

static void dtmf_hw_run_conversion(struct dtmf_decoder_hw *hw)
{
    HAL_StatusTypeDef status;

    status = HAL_DMA_Init(hw->adc.DMA_Handle);
    assert(status == HAL_OK);

    status = HAL_ADC_Start_DMA(&hw->adc,
        (uint32_t*)hw->adc_dma_buf, ARRAY_LEN(hw->adc_dma_buf));
    assert(status == HAL_OK);
}

static void dtmf_hw_process_conversion(int n, struct dtmf_decoder_hw *hw)
{
    float *vec = NULL;
    dtmf_begin_vector_write(n, pdMS_TO_TICKS(0), &vec);
    if (!vec) {
        fprintf(stderr, "Failed to lock decoder FFT buffer %d\r\n", n);
        return;
    }

#if ADC_SAMPLE_DIRECT
    for (int i = 0; i < N_DTMF_SAMPLES; ++i) {
        vec[i] = (float)hw->adc_dma_buf[i];
        vec[i] -= (float)(ADC_VALUE_RANGE - 1);
        vec[i] /= (float)(ADC_VALUE_RANGE);
    }
#elif ADC_SAMPLE_3_2
    int d = 0;
    for (int i = 0; i < N_DTMF_SAMPLES; ++i) {
        vec[i] = (float)hw->adc_dma_buf[d];
        if (i & 1) {
            vec[i] += (float)hw->adc_dma_buf[d - 1];
            vec[i] /= 2.0f;
        }
        vec[i] -= (float)(ADC_VALUE_RANGE - 1);
        vec[i] /= (float)(ADC_VALUE_RANGE);
        if (i & 1) {
            d += 1;
        } else {
            d += 2;
        }
    }
#else
#error !!!
#endif

    dtmf_end_vector_write(n);
}

static void dtmf_hw_reset_after_conversion(struct dtmf_decoder_hw *hw)
{
    HAL_StatusTypeDef status;
    hw->adc.DMA_Handle->Instance->CR &= ~(DMA_SxCR_EN);
    hw->adc.Instance->CR2 &= ~(ADC_CR2_DMA);
    status = HAL_DMA_DeInit(hw->adc.DMA_Handle);
    assert(status == HAL_OK);
}

static void dtmf_hw_thread_loop()
{
    xTaskNotifyWaitIndexed(START_CONVERSION,
        0, ULONG_MAX, NULL, portMAX_DELAY);

    for (size_t i = 0; i < N_DTMF_DECODERS; ++i) {
        dtmf_hw_run_conversion(&dtmf_decoders[i].hw);
    }

    // wait for all conversions to complete
    uint32_t const all = (1u << N_DTMF_DECODERS) - 1;
    uint32_t notified = 0;
    do {
        uint32_t nmask = 0;
        xTaskNotifyWaitIndexed(CONVERSION_DONE,
            notified, ULONG_MAX, &nmask, portMAX_DELAY);
        notified |= nmask;
    } while (notified != all);

    for (size_t i = 0; i < N_DTMF_DECODERS; ++i) {
        dtmf_hw_reset_after_conversion(&dtmf_decoders[i].hw);
    }

    for (size_t i = 0; i < N_DTMF_DECODERS; ++i) {
        dtmf_hw_process_conversion(i, &dtmf_decoders[i].hw);
    }
}

static void dtmf_hw_thread(void *unused)
{
    static_assert(configTASK_NOTIFICATION_ARRAY_ENTRIES >= 2);

    UNUSED(unused);

    uint32_t const max_capture_rate = roundf(
        (float)dtmf_platform_get_sample_rate() / (float)N_ADC_SAMPLES
    );
    // make sure we can actually capture the desired number of samples in the
    // requested time period
    assert(max_capture_rate > dtmf_platform_get_capture_rate());

    for (;;) {
        dtmf_hw_thread_loop();
    }
}

static void dtmf_init_hw_common(struct dtmf_decoder_hw *hw)
{
    hw->adc.Init = (ADC_InitTypeDef) {
        .ClockPrescaler = ADC_CLOCKPRESCALER,
        .Resolution = ADC_RESOLUTION,
        .ScanConvMode = ADC_SCAN_ENABLE,
        .ContinuousConvMode = ENABLE,
        .DiscontinuousConvMode = DISABLE,
        .ExternalTrigConv = ADC_SOFTWARE_START,
        .DataAlign = ADC_DATAALIGN_RIGHT,
        .NbrOfConversion = 1,
        .DMAContinuousRequests = DISABLE,
        .EOCSelection = ADC_EOC_SEQ_CONV,
    };

    hw->dma.Init = (DMA_InitTypeDef) {
        .Direction = DMA_PERIPH_TO_MEMORY,
        .PeriphInc = DMA_PINC_DISABLE,
        .MemInc = DMA_MINC_ENABLE,
        .PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD,
        .MemDataAlignment = DMA_MDATAALIGN_HALFWORD,
        .Mode = DMA_NORMAL,
        .Priority = DMA_PRIORITY_HIGH,
        .FIFOMode = DMA_FIFOMODE_DISABLE,
        .MemBurst = DMA_MBURST_SINGLE,
        .PeriphBurst = DMA_PBURST_SINGLE,
    };

    hw->adc.DMA_Handle = &hw->dma;
    hw->dma.Parent = &hw->adc;
}

static void dtmf_init_decoder_0(struct dtmf_decoder_hw *hw)
{
    HAL_StatusTypeDef status;

    __ADC1_CLK_ENABLE();
    __GPIOA_CLK_ENABLE();

    hw->adc.Instance = ADC1;
    hw->dma.Instance = DMA2_Stream0;
    hw->dma.Init.Channel = DMA_CHANNEL_0;

    // ADC Init
    status = HAL_ADC_Init(&hw->adc);
    assert(status == HAL_OK);

    // PA3 => ADC1_IN3
    HAL_GPIO_Init(GPIOA, &(GPIO_InitTypeDef) {
        .Pin = GPIO_PIN_3,
        .Mode = GPIO_MODE_ANALOG,
        .Pull = GPIO_NOPULL
    });

    status = HAL_ADC_ConfigChannel(&hw->adc, &(ADC_ChannelConfTypeDef) {
        .Channel = ADC_CHANNEL_3,
        .Rank = ADC_REGULAR_RANK_1,
        .SamplingTime = ADC_SAMPLETIME,
    });
    assert(status == HAL_OK);
}

#if N_DTMF_DECODERS >= 2
static void dtmf_init_decoder_1(struct dtmf_decoder_hw *hw)
{
    HAL_StatusTypeDef status;

    __ADC2_CLK_ENABLE();
    __GPIOC_CLK_ENABLE();

    hw->adc.Instance = ADC2;
    hw->dma.Instance = DMA2_Stream3;
    hw->dma.Init.Channel = DMA_CHANNEL_1;

    // ADC Init
    status = HAL_ADC_Init(&hw->adc);
    assert(status == HAL_OK);

    // PC0 => ADC2_IN10
    HAL_GPIO_Init(GPIOC, &(GPIO_InitTypeDef) {
        .Pin = GPIO_PIN_0,
        .Mode = GPIO_MODE_ANALOG,
        .Pull = GPIO_NOPULL
    });

    status = HAL_ADC_ConfigChannel(&hw->adc, &(ADC_ChannelConfTypeDef) {
        .Channel = ADC_CHANNEL_10,
        .Rank = ADC_REGULAR_RANK_1,
        .SamplingTime = ADC_SAMPLETIME,
    });
    assert(status == HAL_OK);
}
#endif

void dtmf_platform_init()
{
    __TIM1_CLK_ENABLE();
    __DMA2_CLK_ENABLE();

    for (size_t i = 0; i < N_DTMF_DECODERS; ++i) {
        dtmf_init_hw_common(&dtmf_decoders[i].hw);
    }

    dtmf_init_decoder_0(&dtmf_decoders[0].hw);
#if N_DTMF_DECODERS >= 2
    dtmf_init_decoder_1(&dtmf_decoders[1].hw);
#endif

    HAL_StatusTypeDef status;

    // TIM1 init
    status = HAL_TIM_PWM_Init(&dtmf_hw_timer);
    assert(status == HAL_OK);

    status = HAL_TIM_PWM_ConfigChannel(&dtmf_hw_timer, &(TIM_OC_InitTypeDef) {
        .OCMode = TIM_OCMODE_PWM1,
        .OCIdleState = TIM_OCIDLESTATE_RESET,
        .Pulse = (DTMF_TIMER_PERIOD + 1) / 2,
        .OCPolarity = TIM_OCPOLARITY_LOW,
        .OCFastMode = TIM_OCFAST_DISABLE,
    }, TIM_CHANNEL_1);
    assert(status == HAL_OK);

    HAL_NVIC_SetPriority(TIM1_CC_IRQn, 10, 0);
    HAL_NVIC_EnableIRQ(TIM1_CC_IRQn);
    HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 9, 0);
    HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);
    HAL_NVIC_SetPriority(DMA2_Stream3_IRQn, 9, 0);
    HAL_NVIC_EnableIRQ(DMA2_Stream3_IRQn);

    HAL_TIM_PWM_Start_IT(&dtmf_hw_timer, TIM_CHANNEL_1);

    dtmf_hw_thread_task = xTaskCreateStatic(
        dtmf_hw_thread,
        "dtmf_hw",
        ARRAY_LEN(dtmf_hw_thread_stack),
        NULL,
        configMAX_PRIORITIES - 1,
        dtmf_hw_thread_stack,
        &dtmf_hw_thread_task_state
    );

    fprintf(stderr, "capture rate=%"PRIu32"\r\n", dtmf_platform_get_capture_rate());
    fprintf(stderr, "sample rate=%"PRIu32"\r\n", dtmf_platform_get_sample_rate());
}


uint32_t dtmf_platform_get_capture_rate()
{
    static uint32_t memo = 0;
    if (memo == 0) {
        uint32_t clock = stm32f7_get_timclk(TIM1);
        uint32_t divisor = (DTMF_TIMER_PRESCALER + 1) * (DTMF_TIMER_PERIOD + 1);
        memo = UDIV_ROUND_CLOSEST(clock, divisor);
    }
    return memo;
}

uint32_t dtmf_platform_get_sample_rate()
{
    static uint32_t memo = 0;
    if (memo == 0) {
        uint32_t clock = stm32f7_get_adcclk();
        uint32_t divisor = (N_ADC_CONVERSION_CYCLES + N_ADC_SAMPLE_CYCLES)
            * ADC_PRESCALER;
#if ADC_SAMPLE_3_2
        divisor *= 3;
        divisor /= 2;
#endif
        memo = UDIV_ROUND_CLOSEST(clock, divisor);
    }
    return memo;
}
