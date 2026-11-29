/*
 * game_dot.c - hardware test and template for real games.
 * Move a dot with 2/4/6/8. Press 5 to leave a trail.
 * If the dot moves the wrong way, fix the flags in matrix.h, not this file.
 */
#include "game.h"
#include "matrix.h"

static int8_t  px, py;
static uint8_t trail;

static void init(void)
{
    px = MATRIX_W / 2;
    py = MATRIX_H / 2;
    trail = 0;
    matrix_clear();
}

static void on_key(char k)
{
    switch (k) {
    case '2': if (py > 0)            py--; break;
    case '8': if (py < MATRIX_H - 1) py++; break;
    case '4': if (px > 0)            px--; break;
    case '6': if (px < MATRIX_W - 1) px++; break;
    case '5': trail = !trail; matrix_clear(); break;
    }
}

static uint8_t update(void)
{
    if (!trail) matrix_clear();
    matrix_set(px, py, 1);
    return 1;   /* never ends on its own */
}

const game_t game_dot = { "DOT", init, on_key, update, 30 };
