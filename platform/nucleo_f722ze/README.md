Platform `nucleo_f722ze` targets STMicro's Nucleo F722ZE development board. This
board features the STM32F722ZET6U, a 216MHz Cortex-M7 MCU with 144 pins.

# Pin Mapping

| Pin      | Function                                                         |
|:-------- |:---------------------------------------------------------------- |
| PA3      | DTMF decoder 1 input |
| PC0      | DTMF decoder 2 input |
| PD12     | Tone generator 1 output |
| PD13     | Tone generator 2 output |
| PD14     | Tone generator 3 output |

# Peripheral Allocations

| Peripheral        | Function                                                |
|:----------------- |:------------------------------------------------------- |
| ADC1              | DTMF decoder |
| ADC2              | DTMF decoder |
| DMA1 Stream 0     | Tone generator 1 |
| DMA1 Stream 3     | Tone generator 2 |
| DMA1 Stream 7     | Tone generator 3 |
| DMA2 Stream 0     | DTMF decoder |
| DMA2 Stream 3     | DTMF decoder |
| TIM1              | DTMF decoder |
| TIM4              | Tone generators  |
