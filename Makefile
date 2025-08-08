# third-party paths
CMSIS:=thirdparty/CMSIS_6-6.2.0/CMSIS
CMSIS_DSP:=thirdparty/CMSIS-DSP-1.16.2
STCUBEG0:=thirdparty/STM32CubeG0-master
STCUBEM7:=thirdparty/STM32CubeF7-master
RTT:=thirdparty/SEGGER_RTT_V792o
XMCLIB:=thirdparty/mtb-xmclib-cat3-release-v4.6.0
FREERTOS:=thirdparty/FreeRTOS-KernelV11.2.0
LIBFFT:=thirdparty/libFFT-master

include config.mk
include platform/$(PLATFORM)/$(PLATFORM).mk

BUILD_DIR:=build

C_SOURCES+=\
  $(wildcard src/*.c)\
  $(wildcard src/dtmf/*.c)\
  $(wildcard src/info/*.c)\
  $(wildcard src/linecard/*.c)\
  $(wildcard src/ringer/*.c)\
  $(wildcard src/sine/*.c)\
  $(wildcard src/tonegen/*.c)\
  $(wildcard src/trunk/*.c)\
  $(wildcard src/platform/$(PLATFORM)/*.c)\
  $(wildcard $(FREERTOS_PORTABLE)/*.c)\
  $(wildcard $(FREERTOS)/*.c)\
  $(wildcard $(LIBFFT)/*.c)

S_SOURCES+=\
  $(wildcard src/platform/$(PLATFORM)/*.S)

C_INCLUDES+=\
  src/\
  src/platform/$(PLATFORM)/include\
  $(FREERTOS_PORTABLE)\
  $(FREERTOS)/include\
  $(LIBFFT)

ifeq ($(BUILD),RELEASE)
CFLAGS+=-O2
CFLAGS+=-DNDEBUG
CFLAGS+=-Wno-unused-but-set-variable
CFLAGS+=-Wno-unused-variable
OUTPUT_PREFIX:=release
else
CFLAGS+=-ggdb -O0
OUTPUT_PREFIX:=debug
endif

APP_ELF:=$(BUILD_DIR)/$(OUTPUT_PREFIX)-$(PLATFORM).elf
APP_HEX:=$(BUILD_DIR)/$(OUTPUT_PREFIX)-$(PLATFORM).hex
APP_BIN:=$(BUILD_DIR)/$(OUTPUT_PREFIX)-$(PLATFORM).bin


CFLAGS+=\
  -Wall -Wextra\
  -std=gnu11\
  -ffunction-sections\
  -fdata-sections\
  $(foreach inc,$(C_INCLUDES),-I$(inc))


C_OBJECTS:=$(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SOURCES))
S_OBJECTS:=$(patsubst %.S,$(BUILD_DIR)/%.o,$(S_SOURCES))

BUILD_DIRS:=$(sort\
  $(foreach obj,$(C_OBJECTS),$(dir $(obj)))\
  $(foreach obj,$(S_OBJECTS),$(dir $(obj)))\
)

LDFLAGS+=\
  -Wl,--print-memory-usage\
  -Wl,--gc-sections

build: $(APP_ELF) $(APP_HEX) $(APP_BIN)
	$(info Done!)

$(APP_HEX): $(APP_ELF) | $(BUILD_DIRS)
	$(info Generate: $(notdir $@))
	@$(OBJCOPY) -O ihex $< $@

$(APP_BIN): $(APP_ELF) | $(BUILD_DIRS)
	$(info Generate: $(notdir $@))
	@$(OBJCOPY) -O binary $< $@

$(APP_ELF): $(C_OBJECTS) $(S_OBJECTS) $(LDSCRIPT) | $(BUILD_DIRS)
	$(info Link: $(notdir $@))
	@$(CC) $(LDFLAGS) $(CFLAGS) -o $@ $(C_OBJECTS) $(S_OBJECTS) -T$(LDSCRIPT)


$(C_OBJECTS) : $(BUILD_DIR)/%.o : %.c Makefile platform/$(PLATFORM)/$(PLATFORM).mk config.mk | $(BUILD_DIRS)
	$(info Compile: $(notdir $<))
	@$(CC) -c $(CFLAGS) -MMD $< -o $@

$(S_OBJECTS): $(BUILD_DIR)/%.o : %.S Makefile platform/$(PLATFORM)/$(PLATFORM).mk config.mk | $(BUILD_DIRS)
	$(info Compile: $(notdir $<))
	@$(CC) -c $(CFLAGS) -MMD $< -o $@

$(BUILD_DIRS):
	@mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)

check:
	ruby scripts/check-copyright.rb src

-include $(C_OBJECTS:%.o=%.d)
