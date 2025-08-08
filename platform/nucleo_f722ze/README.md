Platform `nucleo_f722ze` targets STMicro's Nucleo F722ZE development board. This
board features the STM32F722ZET6U, a 216MHz Cortex-M7 MCU with 144 pins.

# Feature Set

- 3 Tone generators, 8-bit 84.4 kHz
- 2 DTMF decoders, 60 Hz detection rate
- 8 Ringers

# I/O Map

| Pin       | Function                  | Position                             |
|:--------- |:------------------------- |:------------------------------------ |
| PA0       | Ringer 1 output           | CN10-29, CN11-28 |
| PA1       | Ringer 2 output           | CN11-30, CN11-30 |
| PA2       | Ringer 3 output           | CN12-35 |
| PA3       | Ringer 4 output           | CN9-1, CN12-37  |
| PA4       | Ringer 2 enable           | CN11-32 |
| PA5       | Ringer state indicator    | CN7-10, CN12-11 |
| PA6       | Ringer 5 output           | CN7-12, CN12-13 |
| PA7       | Ringer 6 output           | CN7-14, CN12-15 |
| PB0       | Ringer 7 output           | CN10-31, CN11-34 |
| PB1       | Ringer 8 output           | CN10-7 |
| PB5       | Ringer 6 enable           | CN7-13, CN12-29 |
| PB10      | Card 7 hook status        | CN10-32 |
| PB13      | Card 5 hook status        | CN7-9 |
| PC0       | DTMF decoder 2 input      | CN9-3, CN11-38 |
| PC1       | Card 2 hook status        | CN11-36 |
| PC3       | DTMF decoder 1 input      | CN9-5, CN11-37 |
| PC7       | Ringer 5 enable           | CN7-11, CN12-19 |
| PD6       | Card 4 hook status        | CN9-4 |
| PD7       | Ringer 4 enable           | CN9-2, CN11-45 |
| PD12      | Tone generator 1 output   | CN10-21, CN12-43 |
| PD13      | Tone generator 2 output   | CN10-19, CN12-41 |
| PD14      | Tone generator 3 output   | CN7-16, CN12-46 |
| PD15      | Card 6 hook status        | CN7-18 |
| PE11      | Ringer 8 enable           | CN10-6 |
| PE12      | Card 1 hook status        | CN10-26 |
| PE14      | Ringer 1 enable           | CN10-28, CN12-51 |
| PE15      | Ringer 7 enable           | CN10-30, CN12-53 |
| PF4       | Card 3 hook status        | CN12-38 |
| PF5       | Ringer 3 enable           | CN12-36 |
| PF14      | Card 8 hook status        | CN10-8 |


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
| TIM2              | Ringer |
| TIM3              | Ringer 5-8 |
| TIM4              | Tone generators |
| TIM5              | Ringer 1-4 |
