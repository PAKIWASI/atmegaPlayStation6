/*
  MAX7219 32x8 (FC-16 style, 4 chained 8x8) framebuffer driver

  Wiring (hardware SPI, Arduino Uno pin names):
    VCC -> 5V  GND -> GND
    DIN -> D11 (PB3, MOSI)
    CLK -> D13 (PB5, SCK)
    CS  -> D10 (PB2, SS)

  256 LEDs (8x8x4) can't be wired to 20 pins directly. The MAX7219 handles it, you send it 8 bytes (one per row),
  and it multiplexes the LEDs at about 800Hz.
  MAX7219 is a 16-bit shift register. Each command is 2 bytes:
    (byte1: register address,   byte2: data)

  To write data, we first pull CS low, send 4 commands (8 bytes)
  EACH NEW 16 BITS PUSHES THE PREVIOUS 16 BITS INTO THE NEXT CHIP
  Then we pull CS high. All 4 chips latch the command currently sitting in them.
  So the first command sent ends p in the farthest chip.
  That's why we only need 8 bytes (one per row), to write the full 32 bit row, we send 4 commands for the same
  row register. Each command lands in each chip

  The MAX7219 protocol is plain SPI mode 0 (clock idle low, data sampled on the rising edge, MSB first).
  The Atmega328P has hardware SPI on fixed pins: MOSI = PB3(D11), SCK = PB5(D13). CS can be any pin.

  Coordinates: x = 0..31 left to right, y = 0..7 top to bottom.
  We draw into the RAM framebuffer, then call matrix_flush() once per frame.
*/

#ifndef MATRIX_H
#define MATRIX_H

#include "common.h"


// how many blocks we have of 8x8 dot display
#define MATRIX_MODULES 4
// the screen is ultra wide
#define MATRIX_WIDTH (MATRIX_MODULES * 8)
// the height of screen
#define MATRIX_HEIGHT 8


// Matrix API

// set up SPI and the chips (brightness, masked to 0..15)
void matrix_init(u8 intensity);
// change intensity (brightness) later. 0-15
void matrix_set_intensity(u8 intensity);
// all pixels off
void matrix_clear(void);
// all pixels on
void matrix_fill(void);
// set or clear one pixel, clips out of range ones
void matrix_set(u8 x, u8 y, u8 on);
// read pixel value, 0 if out of range
u8 matrix_get(u8 x, u8 y);
// flip a pixel
void matrix_toggle(u8 x, u8 y);
// push the RAM framebuffer to the hardware, only if something changed
void matrix_flush(void);



#endif // MATRIX_H
