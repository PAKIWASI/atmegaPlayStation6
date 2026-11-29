/*
  menu and game loop
  Menu: A = next game, B = previous game, # = start (or press the game's number)
  In a game: # to pause/ play, D = back to menu
*/

#include "arena.h"
#include "common.h"
#include "game.h"
#include "gfx.h"
#include "keypad.h"
#include "matrix.h"
#include "timer.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <stdlib.h>


#define SCAN_MS    10
#define BRIGHTNESS 2 // keep low on USB power: full brightness can pull over 1 A


static Game* const games[] = {
    &game_dot,
    &game_dot2,
};
#define GAME_COUNT 2

// game states: either in menu or in game
typedef enum {
    ST_MENU,
    ST_PLAY,
    // ST_PAUSE,
} STATE;


// draw the game's name with index sel
static void menu_draw(u8 sel)
{
    matrix_clear();
    i8 x = gfx_number(0, 1, sel + 1);
    gfx_text(x + 1, 1, games[sel]->name);
}

int main(void)
{
    timer_init();
    matrix_init(BRIGHTNESS);
    keypad_init();
    u8    STK_ARR[512];
    Arena a;
    Arena_create(&a, STK_ARR, sizeof STK_ARR);
    sei();

    // init each game with arena storage
    for (u8 i = 0; i < GAME_COUNT; i++) {
        games[i]->store = &a;
    }

    STATE state     = ST_MENU; // start in menu
    u8    sel       = 0;       // selected
    u32   last_scan = 0, last_tick = 0;

    Game* g = games[0]; // the current game

    menu_draw(sel);

    while (true) {
        u32 now = millis();

        // Unsigned subtraction stays correct when millis() wraps around
        if (now - last_scan >= SCAN_MS) {
            last_scan = now;
            keypad_scan();
        }

        char k = keypad_get();

        // we are in the menu, gotta pick
        if (state == ST_MENU) {
            i8 pick = -1;
            if (k == 'A') { // goto next game
                sel = (sel + 1) % GAME_COUNT;
                menu_draw(sel);
            } else if (k == 'B') { // goto previous game
                sel = sel ? sel - 1 : GAME_COUNT - 1;
                menu_draw(sel);
            } else if (k == '#') { // select the game
                pick = sel;
            } else if (k >= '1' && k <= '9' && (u8)(k - '1') < GAME_COUNT) {
                pick = k - '1'; // go directly to a game by number
            }

            if (pick >= 0) {
                sel = pick;
                g   = games[sel];
                srand((unsigned)now); // human press timing makes a usable seed
                keypad_flush();

                Arena_clear(&a);
                if (!g->init(g)) {
                    menu_draw(sel);
                    continue; // stay in menu if init fails
                }

                last_tick = now;
                state     = ST_PLAY; // swithc to play state
            }
        //} else if (state == ST_PAUSE) {
         //   if (k == 'D') {
         //       keypad_flush();
         //       menu_draw(sel);
         //       state = ST_MENU;
         //       Arena_clear(&a);   // clear this game's data
         //   } else if (k == '#') { // unpause
         //       state = ST_PLAY;
         //   }
        } else {
            // we are in a game, gotta play

            if (k == 'D') { // always go back to menu
                keypad_flush();
                menu_draw(sel);
                state = ST_MENU;
                Arena_clear(&a);   // clear this game's data
            //} else if (k == '#') { // if '#' pressed during a game: Pause
            //    state = ST_PAUSE;
            } else {
                if (k) {
                    g->on_key(g, k); // TODO: how to handle keypad_is_down???
                }
                if (now - last_tick >= g->tick_ms) {
                    last_tick = now;
                    if (!g->update(g)) { // if false is returns, game exited
                        keypad_flush();
                        menu_draw(sel);
                        state = ST_MENU; // back to menu
                    }
                }
            }
        }

        matrix_flush(); // no-op when nothing changed
    }

    Arena_destroy(&a);
    return 0;
}
