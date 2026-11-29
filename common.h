
// common stuff for all code

#ifndef COMMON_H
#define COMMON_H

#include <stdbool.h>
#include <stdint.h>

// i dont wanna write this long ass type!

typedef uint8_t u8;

typedef int8_t i8;

typedef uint16_t u16;

typedef uint32_t u32;



// atmega328p is 16Mhz
#ifndef F_CPU
#define F_CPU 16000000UL
#endif


#endif // COMMON_H
