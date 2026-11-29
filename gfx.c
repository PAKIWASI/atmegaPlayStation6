#include "gfx.h"
#include "common.h"
#include "matrix.h"

#include <avr/pgmspace.h>


// 5 rows per glyph, 3 bits per row, bit 2 = left column. Stored in flash
static const u8 font_digits[10][FONT_H] PROGMEM = {
    {0b111, 0b101, 0b101, 0b101, 0b111}, // 0
    {0b010, 0b110, 0b010, 0b010, 0b111}, // 1
    {0b111, 0b001, 0b111, 0b100, 0b111}, // 2
    {0b111, 0b001, 0b111, 0b001, 0b111}, // 3
    {0b101, 0b101, 0b111, 0b001, 0b001}, // 4
    {0b111, 0b100, 0b111, 0b001, 0b111}, // 5
    {0b111, 0b100, 0b111, 0b101, 0b111}, // 6
    {0b111, 0b001, 0b010, 0b010, 0b010}, // 7
    {0b111, 0b101, 0b111, 0b101, 0b111}, // 8
    {0b111, 0b101, 0b111, 0b001, 0b111}, // 9
};

static const u8 font_alpha[26][FONT_H] PROGMEM = {
    {0b010, 0b101, 0b111, 0b101, 0b101}, // A
    {0b110, 0b101, 0b110, 0b101, 0b110}, // B
    {0b011, 0b100, 0b100, 0b100, 0b011}, // C
    {0b110, 0b101, 0b101, 0b101, 0b110}, // D
    {0b111, 0b100, 0b110, 0b100, 0b111}, // E
    {0b111, 0b100, 0b110, 0b100, 0b100}, // F
    {0b011, 0b100, 0b101, 0b101, 0b011}, // G
    {0b101, 0b101, 0b111, 0b101, 0b101}, // H
    {0b111, 0b010, 0b010, 0b010, 0b111}, // I
    {0b001, 0b001, 0b001, 0b101, 0b010}, // J
    {0b101, 0b101, 0b110, 0b101, 0b101}, // K
    {0b100, 0b100, 0b100, 0b100, 0b111}, // L
    {0b101, 0b111, 0b111, 0b101, 0b101}, // M
    {0b110, 0b101, 0b101, 0b101, 0b101}, // N
    {0b010, 0b101, 0b101, 0b101, 0b010}, // O
    {0b110, 0b101, 0b110, 0b100, 0b100}, // P
    {0b010, 0b101, 0b101, 0b110, 0b011}, // Q
    {0b110, 0b101, 0b110, 0b101, 0b101}, // R
    {0b011, 0b100, 0b010, 0b001, 0b110}, // S
    {0b111, 0b010, 0b010, 0b010, 0b010}, // T
    {0b101, 0b101, 0b101, 0b101, 0b111}, // U
    {0b101, 0b101, 0b101, 0b101, 0b010}, // V
    {0b101, 0b101, 0b111, 0b111, 0b101}, // W
    {0b101, 0b101, 0b010, 0b101, 0b101}, // X
    {0b101, 0b101, 0b010, 0b010, 0b010}, // Y
    {0b111, 0b001, 0b010, 0b100, 0b111}, // Z
};


static const u8 font_dash[FONT_H] PROGMEM = {0, 0, 0b111, 0, 0};


void gfx_hline(u8 x, u8 y, u8 w, bool on)
{
    for (u8 i = 0; i < w; i++) {
        matrix_set(x + i, y, on);
    }
}

void gfx_vline(u8 x, u8 y, u8 h, bool on)
{
    for (u8 i = 0; i < h; i++) {
        matrix_set(x, y + i, on);
    }
}

void gfx_rect(u8 x, u8 y, u8 w, u8 h, bool on)
{
    gfx_hline(x, y, w, on);
    gfx_hline(x, y + h - 1, w, on);
    gfx_vline(x, y, h, on);
    gfx_vline(x + w - 1, y, h, on);
}

void gfx_fill_rect(u8 x, u8 y, u8 w, u8 h, bool on)
{
    for (u8 j = 0; j < h; j++) {
        gfx_hline(x, y + j, w, on);
    }
}


void gfx_sprite_P(u8 x, u8 y, const u8* rows_P, u8 w, u8 h)
{
    for (u8 j = 0; j < h; j++) {
        u8 bits = pgm_read_byte(&rows_P[j]);
        for (u8 i = 0; i < w; i++) {
            if (bits & (0x80 >> i)) {
                matrix_set(x + i, y + j, 1);
            }
        }
    }
}

static const u8* glyph_for(char c)
{
    if (c >= 'a' && c <= 'z') {
        c -= 'a' - 'A';
    }
    if (c >= '0' && c <= '9') {
        return font_digits[c - '0'];
    }
    if (c >= 'A' && c <= 'Z') {
        return font_alpha[c - 'A'];
    }
    if (c == '-') {
        return font_dash;
    }
    return 0; // space and unknown chars: blank
}

u8 gfx_char(u8 x, u8 y, char c)
{
    const u8* g = glyph_for(c);
    if (g) {
        for (u8 row = 0; row < FONT_H; row++) {
            u8 bits = pgm_read_byte(&g[row]);
            for (u8 col = 0; col < FONT_W; col++) {
                if (bits & (0b100 >> col)) {
                    matrix_set(x + col, y + row, 1);
                }
            }
        }
    }
    return x + FONT_ADV;
}

u8 gfx_text(u8 x, u8 y, const char* s)
{
    while (*s) {
        x = gfx_char(x, y, *s++);
    }
    return x;
}

u8 gfx_number(u8 x, u8 y, u16 n)
{
    char buf[6];
    utoa(n, buf, 10);
    return gfx_text(x, y, buf);
}

u8 gfx_text_width(const char* s)
{
    u8 n = 0;
    while (*s++) {
        n++;
    }
    return n ? (u8)(n * FONT_ADV - 1) : 0;
}
