/*
 * gfx.h - drawing primitives and 3x5 font on top of matrix.h
 * All functions clip, so drawing partly off-screen is safe (use it for scrolling).
 */
#ifndef GFX_H
#define GFX_H

#include <stdint.h>

#define FONT_W      3
#define FONT_H      5
#define FONT_ADV    (FONT_W + 1)   /* 1 px gap: 8 characters fit across 32 px */

void    gfx_hline(int8_t x, int8_t y, int8_t w, uint8_t on);
void    gfx_vline(int8_t x, int8_t y, int8_t h, uint8_t on);
void    gfx_rect(int8_t x, int8_t y, int8_t w, int8_t h, uint8_t on);
void    gfx_fill_rect(int8_t x, int8_t y, int8_t w, int8_t h, uint8_t on);

/* Sprite in flash: one byte per row, bit 7 = leftmost pixel, w <= 8.
 * Only "on" bits are drawn (transparent background). */
void    gfx_sprite_P(int8_t x, int8_t y, const uint8_t *rows_P, uint8_t w, uint8_t h);

/* Text: 0-9, A-Z (lowercase is mapped to uppercase), space, '-'.
 * Returns the x position after the drawn text. */
int8_t  gfx_char(int8_t x, int8_t y, char c);
int8_t  gfx_text(int8_t x, int8_t y, const char *s);
int8_t  gfx_number(int8_t x, int8_t y, uint16_t n);
uint8_t gfx_text_width(const char *s);

#endif
