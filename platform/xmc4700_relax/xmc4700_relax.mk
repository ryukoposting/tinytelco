CC:=arm-none-eabi-gcc
OBJCOPY:=arm-none-eabi-objcopy

FREERTOS_PORTABLE:=$(FREERTOS)/portable/GCC/ARM_CM4F

LDSCRIPT:=platform/xmc4700_relax/xmc4700_relax.ld

C_SOURCES+=\
  $(wildcard src/platform/newlib/*.c)\
  $(wildcard thirdparty/SEGGER_RTT_V792o/RTT/*.c)\
  $(XMCLIB)/CMSIS/Infineon/COMPONENT_XMC4700/Source/system_XMC4700.c\
  $(XMCLIB)/XMCLib/src/xmc_gpio.c\
  $(XMCLIB)/XMCLib/src/xmc_eru.c\
  $(XMCLIB)/XMCLib/src/xmc_math.c\
  $(XMCLIB)/XMCLib/src/xmc_dma.c\
  $(XMCLIB)/XMCLib/src/xmc_vadc.c\
  $(XMCLIB)/XMCLib/src/xmc_wdt.c\
  $(XMCLIB)/XMCLib/src/xmc_ccu4.c\
  $(XMCLIB)/XMCLib/src/xmc_ccu8.c\
  $(XMCLIB)/XMCLib/src/xmc4_gpio.c\
  $(XMCLIB)/XMCLib/src/xmc4_flash.c\
  $(XMCLIB)/XMCLib/src/xmc4_scu.c\
  $(XMCLIB)/XMCLib/src/xmc4_eru.c

C_INCLUDES+=\
  $(CMSIS)/Core/Include\
  $(XMCLIB)/CMSIS/Infineon/COMPONENT_XMC4700/Include\
  $(XMCLIB)/XMCLib/inc\
  $(RTT)/RTT

S_SOURCES+=\
  $(XMCLIB)/CMSIS/Infineon/COMPONENT_XMC4700/Source/TOOLCHAIN_GCC_ARM/startup_XMC4700.S\
  $(XMCLIB)/XMCLib/src/COMPONENT_CM4/TOOLCHAIN_GCC_ARM/xmc_common_gcc.S

ifeq ($(BUILD),RELEASE)
else
CFLAGS+=-DXMC_ASSERT_ENABLE=1
endif

CFLAGS+=\
  -mcpu=cortex-m4\
  -mthumb\
  -mfloat-abi=hard\
  -DXMC4700_F144x2048\
  -DXMC4700_RELAX\
  --specs=nosys.specs\
  -static\
  -lc\
  -lm

