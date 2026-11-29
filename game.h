/*
 * game.h - interface every game implements
 *
 * The main loop owns timing, input and the menu. A game only reacts:
 *   init()     reset state when the game is picked
 *   on_key(k)  a key was just pressed (use keypad_is_down() for held keys)
 *   update()   one game tick: move things, then redraw the framebuffer.
 *              Return 0 when the game is over to go back to the menu.
 *   tick_ms    how often update() runs. Change the speed by changing this.
 *
 * 'D' is reserved by the main loop: it always exits to the menu.
 */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>

typedef struct {
    const char *name;           /* up to 6 chars, shown in the menu */
    void    (*init)(void);
    void    (*on_key)(char key);
    uint8_t (*update)(void);
    uint16_t tick_ms;
} game_t;

/* Add one extern line per game here, and an entry in the table in main.c */
extern const game_t game_dot;

#endif
