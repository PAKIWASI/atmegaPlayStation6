/*
  menu and game loop
  Menu: A = previous game, B = next game, # = start (or press the game's number)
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
#include <stdio.h>


#define SCAN_MS    10
#define BRIGHTNESS 2 // keep low on USB power: full brightness can pull over 1 A

static Game* const games[] = {
    &game_dot,
    &game_dot2,
    &game_dot3,
};
#define GAME_COUNT 3

// game states
typedef enum {
    ST_MENU,
    ST_PLAY,
    ST_PAUSE,
} STATE;


void draw_menu(u8 sel);
void draw_pause(void);


int main(void)
{
    timer_init();
    matrix_init(BRIGHTNESS);
    keypad_init();

    u8    STK_ARR[512];
    Arena a;
    Arena_create(&a, STK_ARR, sizeof STK_ARR);

    sei(); // enable interrupts

    for (u8 i = 0; i < GAME_COUNT; i++) {
        // init each game with arena storage
        games[i]->store = &a;
        // each game must implement the api
        if (!games[i]->init || !games[i]->input || !games[i]->update || !games[i]->draw) {
            matrix_clear();
            const char* text = "NO API";
            gfx_text((MATRIX_WIDTH - gfx_text_width(text)) / 2, 1, text);
            while (true) {
                matrix_flush();
            }
        }
    }

    STATE state       = ST_MENU; // start in menu
    u8    sel         = 0;       // selected
    bool  drawn_pause = false;   // true if we have drawn the pause screen in the current PAUSE state

    u32 last_scan = 0;
    u32 last_tick = 0;

    Game* g = games[0]; // the current game


    while (true) {
        u32 now = millis(); // get current "time"

        // scan keypad every SCAN_MS
        if (now - last_scan >= SCAN_MS) {
            last_scan = now;
            keypad_scan();
        }

        char k = keypad_get(); // get one char from queue

        // common case: always go to the menu when D is pressed
        if (k == 'D') {
            keypad_flush();
            Arena_clear(&a); // clear this game's data
            state = ST_MENU;
            sel   = 0;
        }

        if (state == ST_MENU) {
            draw_menu(sel);
            if (k == 'A') {                                // previous game
                sel = (sel + GAME_COUNT - 1) % GAME_COUNT; // to handle underflow
            } else if (k == 'B') {                         // next game
                sel = (sel + 1) % GAME_COUNT;
            } else if (k == '#') { // play the selected game
                g = games[sel];
                Arena_clear(&a);
                if (g->init(g)) { // only play if init succeeded
                    keypad_flush();
                    last_tick = now; // so the first update isn't instant
                    state     = ST_PLAY;
                }
            }
        } else if (state == ST_PAUSE) {
            if (!drawn_pause) {
                draw_pause();
                drawn_pause = true;
            }
            if (k == '#') { // unpause
                state       = ST_PLAY;
                drawn_pause = false;
            }
        } else {
            // we are in a game, gotta play
            if (k == '#') { // if '#' pressed during a game: Pause
                state = ST_PAUSE;
            } else {
                if (k && g->input) {
                    // give the game the user input
                    g->input(g, k);
                }
                if (now - last_tick >= g->tick_ms) {
                    last_tick = now;
                    // apply the game's logic to update it's state
                    if (!g->update(g)) { // if false is returns, game exited
                        keypad_flush();
                        Arena_clear(&a); // clear this game's data
                        state = ST_MENU; // back to menu
                    } else {             // dont call draw if update returned false
                        // draw the game on screen
                        g->draw(g);
                    }
                }
            }
        }

        matrix_flush(); // no-op when nothing changed
    }

    // never reached
    Arena_destroy(&a);
    return 0;
}

void draw_menu(u8 sel)
{
    static u8 set = 255;
    if (set == sel) {
        return; // only update if sel changes
    }
    set = sel;
    matrix_clear();
    char text[16] = {0};
    snprintf(text, 16, ">%s", games[set]->name);
    gfx_text((MATRIX_WIDTH - gfx_text_width(text)) / 2, 1, text);
}

void draw_pause(void)
{
    matrix_clear();
    const char* text = "PAUSED";
    gfx_text((MATRIX_WIDTH - gfx_text_width(text)) / 2, 1, text);
}
