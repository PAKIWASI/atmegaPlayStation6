
// common stuff for all code

#ifndef COMMON_H
#define COMMON_H

#include <stdbool.h>
#include <stdint.h>

// i dont wanna write this long ass type!

typedef uint8_t u8;

typedef int8_t i8;

typedef uint16_t u16;

typedef int16_t i16;

typedef uint32_t u32;



// atmega328p is 16Mhz
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

// screen size

// how many blocks we have of 8x8 dot display
#define MATRIX_MODULES 4
// the screen is ultra wide
#define MATRIX_WIDTH (MATRIX_MODULES * 8)
// the height of screen
#define MATRIX_HEIGHT 8

// how often to scan keypad

#define SCAN_MS 10

// brighness of the dots on hte matrix

#define BRIGHTNESS 2 // keep low on USB power: full brightness can pull over 1 A



// TODO: if we ever run out of flash, we can stop using stdio.h and string.h and those functions manually


#endif // COMMON_H
