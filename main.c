/*
  menu and game loop
  Menu: A = next game, B = previous game, # = start (or press the game's number).
  In a game: D = back to menu.
 */

#include "common.h"
#include "matrix.h"
#include "gfx.h"
#include "keypad.h"
#include "timer.h"
#include "game.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdlib.h>



#define SCAN_MS     10
#define BRIGHTNESS  2       /* keep low on USB power: full brightness can pull over 1 A */

static const game_t *const games[] = {
    &game_dot,
    /* &game_snake, &game_pong, ... */
};
#define GAME_COUNT (sizeof games / sizeof games[0])

typedef enum { ST_MENU, ST_PLAY } state_t;

static void menu_draw(u8 sel)
{
    matrix_clear();
    int8_t x = gfx_number(0, 1, sel + 1);
    gfx_text(x + 1, 1, games[sel]->name);
}

int main(void)
{
    timer_init();
    matrix_init(BRIGHTNESS);
    keypad_init();
    sei();

    state_t  state = ST_MENU;
    u8  sel = 0;
    u32 last_scan = 0, last_tick = 0;
    const game_t *g = games[0];

    menu_draw(sel);

    for (;;) {
        u32 now = millis();

        /* Unsigned subtraction stays correct when millis() wraps around. */
        if (now - last_scan >= SCAN_MS) {
            last_scan = now;
            keypad_scan();
        }

        char k = keypad_get();

        if (state == ST_MENU) {
            int8_t pick = -1;
            if (k == 'A') { sel = (sel + 1) % GAME_COUNT; menu_draw(sel); }
            else if (k == 'B') { sel = sel ? sel - 1 : GAME_COUNT - 1; menu_draw(sel); }
            else if (k == '#') pick = sel;
            else if (k >= '1' && k <= '9' && (u8)(k - '1') < GAME_COUNT) pick = k - '1';

            if (pick >= 0) {
                sel = pick;
                g = games[sel];
                srand((unsigned)now);   /* human press timing makes a usable seed */
                keypad_flush();
                g->init();
                last_tick = now;
                state = ST_PLAY;
            }
        } else {
            if (k == 'D') {
                keypad_flush();
                menu_draw(sel);
                state = ST_MENU;
            } else {
                if (k) g->on_key(k);
                if (now - last_tick >= g->tick_ms) {
                    last_tick = now;
                    if (!g->update()) {
                        keypad_flush();
                        menu_draw(sel);
                        state = ST_MENU;
                    }
                }
            }
        }

        matrix_flush();   // no-op when nothing changed
    }
}



