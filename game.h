/*
  interface every game implements
 
  The main loop owns timing, input and the menu. A game only reacts:
    init()      reset state when the game is picked. Store must already be configured on game
    input(key)  get every key, immediatly and act on it (if required by game)
    update()    advance to the next state of the game (the next draw)
    draw()      how to display the game state on the matrix

    tick_ms    how often update() runs. Change the speed by changing this

    Put internal state of a game in a struct and cast it from the void* state.
 
  'D' is reserved by the main loop: it always exits to the menu
*/

#ifndef GAME_H
#define GAME_H

#include "arena.h"
#include "common.h"


typedef struct Game {
    const char* name;  // up to 6 chars, shown in the menu
    void*       state; // the internal state of the game
    Arena*      store; // storage for internal state
    u16         tick_ms;

    // Note: need to configure g->arena before calling init
    bool (*init)(struct Game* g);
    void (*input)(struct Game* g, char k);
    bool (*update)(struct Game* g);
    void (*draw)(const struct Game* g);
} Game;


// Add one extern line per game here, and an entry in the table in main.c
extern Game game_dot;
extern Game game_dot2;
extern Game game_dot3;



#endif // GAME_H
