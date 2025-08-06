CC:=arm-none-eabi-gcc
OBJCOPY:=arm-none-eabi-objcopy

FREERTOS_PORTABLE:=$(FREERTOS)/portable/GCC/ARM_CM7/r0p1

LDSCRIPT:=platform/nucleo_f722ze/nucleo_f722ze.ld

C_SOURCES+=\
  $(wildcard src/platform/newlib/*.c)\
  $(wildcard thirdparty/SEGGER_RTT_V792o/RTT/*.c)\
  $(STCUBEM7)/Drivers/STM32F7xx_HAL_Driver/Src/stm32f7xx_hal.c\
  $(STCUBEM7)/Drivers/STM32F7xx_HAL_Driver/Src/stm32f7xx_hal_cortex.c\
  $(STCUBEM7)/Drivers/STM32F7xx_HAL_Driver/Src/stm32f7xx_hal_dma.c\
  $(STCUBEM7)/Drivers/STM32F7xx_HAL_Driver/Src/stm32f7xx_hal_tim.c\
  $(STCUBEM7)/Drivers/STM32F7xx_HAL_Driver/Src/stm32f7xx_hal_tim_ex.c\
  $(STCUBEM7)/Drivers/STM32F7xx_HAL_Driver/Src/stm32f7xx_hal_rcc.c\
  $(STCUBEM7)/Drivers/STM32F7xx_HAL_Driver/Src/stm32f7xx_hal_pwr.c\
  $(STCUBEM7)/Drivers/STM32F7xx_HAL_Driver/Src/stm32f7xx_hal_pwr_ex.c\
  $(STCUBEM7)/Drivers/STM32F7xx_HAL_Driver/Src/stm32f7xx_hal_gpio.c\
  $(STCUBEM7)/Drivers/STM32F7xx_HAL_Driver/Src/stm32f7xx_hal_adc.c\
  $(STCUBEM7)/Drivers/STM32F7xx_HAL_Driver/Src/stm32f7xx_hal_adc_ex.c\
  $(STCUBEM7)/Drivers/STM32F7xx_HAL_Driver/Src/stm32f7xx_hal_iwdg.c

C_INCLUDES+=\
  $(CMSIS)/Core/Include\
  $(STCUBEM7)/Drivers/CMSIS/Device/ST/STM32F7xx/Include\
  $(STCUBEM7)/Drivers/STM32F7xx_HAL_Driver/Inc\
  $(RTT)/RTT

S_SOURCES+=\

ifeq ($(BUILD),RELEASE)
else
CFLAGS+=-DUSE_FULL_ASSERT=1   # TODO
endif

CFLAGS+=\
  -mcpu=cortex-m7\
  -mfloat-abi=hard\
  -mfpu=fpv5-sp-d16\
  -DNUCLEO_F722ZE\
  -DSTM32F722xx\
  -DSINE_LUT_UPSCALE=1\
  --specs=nosys.specs\
  -static\
  -lc\
  -lm
