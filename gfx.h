
/*
  drawing primitives and 3x5 font on top of matrix.h
  All functions clip, so drawing partly off-screen is safe (use it for scrolling).
*/

#ifndef GFX_H
#define GFX_H

#include "common.h"
#include <stdint.h>


#define FONT_W   3
#define FONT_H   5
#define FONT_ADV (FONT_W + 1) // 1 px gap: 8 characters fit across 32 px


// horizontal line
void gfx_hline(u8 x, u8 y, u8 w, bool on);
// vertical line
void gfx_vline(u8 x, u8 y, u8 h, bool on);
// outline of a rectangle
void gfx_rect(u8 x, u8 y, u8 w, u8 h, bool on);
// completely filled rectangle
void gfx_fill_rect(u8 x, u8 y, u8 w, u8 h, bool on);


// draws a bitmap stored in flash (the _P suffix is the AVR convention for pointer to program memory)
// one byte per row, bit 7 = leftmost pixel, w <= 8. Only "on" bits are drawn (transparent background)
// x, y: position to draw. w, h: the size of the sprite pointed to by rows_P
void gfx_sprite_P(u8 x, u8 y, const u8* rows_P, u8 w, u8 h);


// Text: 0-9, A-Z (lowercase is mapped to uppercase), space, '-'.
// Returns the x position after the drawn text, so you can chain tem

u8  gfx_char(u8 x, u8 y, char c);

u8  gfx_text(u8 x, u8 y, const char* s);

u8  gfx_number(u8 x, u8 y, u16 n);
// calcuate pixel width of a string
u8 gfx_text_width(const char* s);


#endif // GFX_H
