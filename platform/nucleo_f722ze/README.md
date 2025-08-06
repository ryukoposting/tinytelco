Platform `nucleo_f722ze` targets STMicro's Nucleo F722ZE development board. This
board features the STM32F722ZET6U, a 216MHz Cortex-M7 MCU/DSP with 144 pins.

# Pin Mapping

| Pin      | Function                                                         |
|:-------- |:---------------------------------------------------------------- |
| PD12     | Tone generator 1 |
| PD13     | Tone generator 2 |
| PD14     | Tone generator 3 |

# Peripheral Allocations

| Peripheral        | Function                                                |
|:----------------- |:------------------------------------------------------- |
| DMA1 Stream 0     | Tone generator 1 |
| DMA1 Stream 3     | Tone generator 2 |
| DMA1 Stream 7     | Tone generator 3 |
| TIM4              | Tone generators  |
