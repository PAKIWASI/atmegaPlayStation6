/*
  interface every game implements
 
  The main loop owns timing, input and the menu. A game only reacts:
    init()     reset state when the game is picked. Store must already be configured on game
    on_key(k)  a key was just pressed (use keypad_is_down() for held keys)
    update()   one game tick: move things, then redraw the framebuffer.
               Return false when the game is over to go back to the menu
    tick_ms    how often update() runs. Change the speed by changing this

    Put internal state of a game in a struct and cast it from the void* state.
 
  'D' is reserved by the main loop: it always exits to the menu
*/

#ifndef GAME_H
#define GAME_H

#include "arena.h"
#include "common.h"

#define WIDTH  32
#define HEIGHT 8


typedef struct Game {
    const char* name;  // up to 6 chars, shown in the menu
    void*       state; // the internal state of the game
    Arena*      store; // storage for internal state
    u16         tick_ms;

    // Note: need to configure g->arena before calling init
    bool (*init)(struct Game* g);
    void (*on_key)(struct Game* g, char key);
    bool (*update)(struct Game* g);
} Game;


// Add one extern line per game here, and an entry in the table in main.c
extern Game game_dot;
extern Game game_dot2;



#endif // GAME_H
