CC = arm-none-eabi-gcc
MCU = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
CFLAGS = $(MCU) -std=gnu89 -Wall -Wextra -O1 -g \
	-DSTM32F407xx -D__PROGRAM_START=main -I. -Ihal -Icmsis
LDFLAGS = $(MCU) -T stm32f407vg.ld --specs=nano.specs \
	-Wl,--gc-sections,--no-warn-rwx-segments

SRC = main.c cmsis/system_stm32f4xx.c \
	hal/stm32f4xx_hal.c hal/stm32f4xx_hal_rcc.c \
	hal/stm32f4xx_hal_gpio.c hal/stm32f4xx_hal_cortex.c \
	hal/stm32f4xx_hal_rcc_ex.c hal/stm32f4xx_hal_dma.c \
	hal/stm32f4xx_hal_i2c.c hal/stm32f4xx_hal_i2s.c hal/stm32f4xx_hal_i2s_ex.c
OBJ = $(addprefix build/, $(notdir $(SRC:.c=.o))) build/startup.o

vpath %.c $(sort $(dir $(SRC)))

leds.elf: $(OBJ) stm32f407vg.ld
	$(CC) $(LDFLAGS) -o $@ $(OBJ)

build/%.o: %.c stm32f4xx_hal_conf.h | build
	$(CC) $(CFLAGS) -c -o $@ $<

build/startup.o: cmsis/startup_stm32f407xx.s | build
	$(CC) $(MCU) -c -o $@ $<

build:
	mkdir -p build

flash: leds.elf
	openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
		-c "program leds.elf verify reset exit"

clean:
	rm -rf build leds.elf compile_commands.json
