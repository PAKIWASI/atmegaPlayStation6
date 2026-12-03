MCU  = atmega328p
F_CPU = 16000000UL
PORT = /dev/ttyACM0

CFLAGS = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Os -std=gnu11 -Wall

all: game.hex

game.elf: *.c *.h
	avr-gcc $(CFLAGS) -o $@ *.c
	avr-size -C --mcu=$(MCU) $@

game.hex: game.elf
	avr-objcopy -O ihex -R .eeprom $< $@

flash: game.hex
	avrdude -c arduino -p m328p -P $(PORT) -b 115200 -U flash:w:$<:i

clean:
	rm -f game.elf game.hex

.PHONY: all flash clean
