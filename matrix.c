#include "matrix.h"
#include "common.h"

#include <avr/io.h>
#include <string.h>


// MAX7219 register addresses. "Digit" registers 0x01 to 0x08 each hold one row of 8 LEDs (one bit per LED)
#define REG_DIGIT0    0x01 // adresses: 0x01..0x08 = rows 0..7
#define REG_DECODE    0x09
#define REG_INTENSITY 0x0A
#define REG_SCANLIMIT 0x0B
#define REG_SHUTDOWN  0x0C // 0 is off and 1 is on
#define REG_TEST      0x0F // 1 is all LEDs on

// Direct port manipulation of the chip-select pin (D10 = PB2). Low = start talking, high = latch the data into the chips.
#define CS_LOW()  (PORTB &= ~(1 << PB2))
#define CS_HIGH() (PORTB |= (1 << PB2))

#define OUT_OF_BOUNDS(x, y) ((x) >= MATRIX_WIDTH || (y) >= MATRIX_HEIGHT)


/*
  Framebuffer in RAM. One bit for each LED. we have 8x4=32 blocks
  Each block is 8 bits

    [][][][][][][][] module 0, rows 0-7. 7 is leftmost on screen
    [][][][][][][][]
    [][][][][][][][]
    [][][][][][][][] module 3, rows 0-7

    fb[y][m] is the 8 pixels of row y in module m.
    Bit 7 is the LEFTMOST pixel of that module

    The MAX7219 wants one byte per row per module, so flushing is a straignt copy
*/
static u8 fb[MATRIX_HEIGHT][MATRIX_MODULES];
// Dirty records that RAM differs from the display, we need to update it.
static u8 dirty;


// Sends one byte and blocks until done
static inline void spi_tx(u8 b)
{
    SPDR = b; // writing starts the transfer
    while (!(SPSR & (1 << SPIF))) {
    }; // wait until the transfer-complete flag sets
}

// Sends the same (register, value) pair 4 times, once per chip, then raises CS.
// The chips are daisy-chained shift registers, so all four capture their pair at the rising edge together.
static void max_all(u8 reg, u8 val)
{
    CS_LOW();
    for (u8 i = 0; i < MATRIX_MODULES; i++) {
        spi_tx(reg);
        spi_tx(val);
    }
    CS_HIGH(); // rising edge latches all chips at once
}

void matrix_init(u8 intensity)
{
    // Make CS (PB2), MOSI (PB3), SCK (PB5) outputs. SS must be an output,
    // otherwise an external low level would knock the SPI out of master mode.
    DDRB |= (1 << PB2) | (1 << PB3) | (1 << PB5);

    CS_HIGH(); // Idle state of CS is high.

    SPCR = (1 << SPE) | (1 << MSTR); // Enable SPI, master mode. Other bits left 0: mode 0, MSB first
    SPSR = (1 << SPI2X);             // Double speed: clock = F_CPU/2 = 8 MHz (under the chip's 10 MHz limit)

    max_all(REG_TEST, 0x00);                  // test mode off
    max_all(REG_DECODE, 0x00);                // raw bit patterns, no BCD font
    max_all(REG_SCANLIMIT, 0x07);             // scan all 8 rows
    max_all(REG_INTENSITY, intensity & 0x0F); // brightness, masked to 4 bits
    max_all(REG_SHUTDOWN, 0x01);              // wake from shutdown

    // start with a blank display
    matrix_clear();
    matrix_flush();
}

void matrix_set_intensity(u8 intensity)
{
    max_all(REG_INTENSITY, intensity & 0x0F);
}

void matrix_clear(void)
{
    memset(fb, 0x00, sizeof fb);
    dirty = 1;
}

void matrix_fill(void)
{
    memset(fb, 0xFF, sizeof fb);
    dirty = 1;
}

/* 
  Writing Pixel (x, y), y is the height and need to convert x into module
  so we can do fb[y][module]

  mask is a byte with one bit set high, the x cord we want
  x / 8 tells us which module we are reffering to, and y is simply the row
  fb[y][x/8] points to the byte that contains the bit we want to set and mask sets that bit
*/
void matrix_set(u8 x, u8 y, bool on)
{
    if (OUT_OF_BOUNDS(x, y)) {
        return; // clip x, y
    }

    u8  mask = 0x80 >> (x & 7); // x&7 = column within module; bit 7 = leftmost
    u8* p    = &fb[y][x >> 3];  // x>>3 = x/8 = which module
    if (on) {
        *p |= mask; // set bit
    } else {
        *p &= ~mask; // or clear it
    }
    dirty = 1;
}

u8 matrix_get(u8 x, u8 y)
{
    if (OUT_OF_BOUNDS(x, y)) {
        return 0;
    }

    // Same addressing; ANDs with the mask and normalizes to 0 or 1 with ? 1 : 0. Returns 0 if out of bounds.
    return (fb[y][x >> 3] & (0x80 >> (x & 7))) ? 1 : 0;
}

void matrix_toggle(u8 x, u8 y)
{
    // Reads the pixel, inverts it with !, writes it back through matrix_set
    matrix_set(x, y, !matrix_get(x, y));
}

/*
  One SPI frame per row: 4 x (register, data) = 8 bytes.
  Bytes shift through the chain, so the FIRST pair sent ends up in the
  chip FARTHEST from DIN. On FC-16 boards that is the leftmost module.

  First we write all the rows of LEFTMOST module, then move to the next one

 */
void matrix_flush(void)
{
    if (!dirty) {
        return; // nothing changed in the framebuffer
    }

    for (u8 r = 0; r < MATRIX_HEIGHT; r++) { // one SPI frame per row
        CS_LOW();
        for (u8 m = 0; m < MATRIX_MODULES; m++) {
            spi_tx(REG_DIGIT0 + r); // row register address (base + offset)
            spi_tx(fb[r][m]);       // that module's pixels
        }
        CS_HIGH(); // latch all 4 chips
    }
    dirty = 0;
}


