CC = arm-none-eabi-gcc
CFLAGS = -std=c89 -Wall -Wextra -pedantic -mcpu=cortex-m4 -mthumb -O1
LDFLAGS = -nostdlib -T stm32f407.ld

leds.elf: main.c stm32f407.ld
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ main.c

flash: leds.elf
	openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program leds.elf verify reset exit"

clean:
	rm -f leds.elf compile_commands.json
