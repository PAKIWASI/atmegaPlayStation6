
#include "arena.h"
#include "common.h"
#include "game.h"

#define MAX_SNAKE 32


// pos_x,pos_y contain the x,y cords of the snake's whole body
// index 0 is the head and len - 1 is the tail
typedef struct {
    i8   pos_x[MAX_SNAKE];
    i8   pos_y[MAX_SNAKE];
    i8   dx, dy;
    u8   len;
    bool start;
} Game_Snake;


static inline void grow_snake(Game_Snake* snk) {}


bool Game_Snake_init(Game* g)
{
    if (!g->store) {
        return false;
    }
    if (!g->name) {
        return false;
    }

    g->state = Arena_alloc(g->store, sizeof(Game_Snake));
    if (!g->state) {
        return false;
    }

    Game_Snake* snk = (Game_Snake*)g->state;
    snk->dx         = 0;
    snk->dy         = -1;    // snake facing up
    snk->start      = false; // start still
    // the minimum length is 2
    snk->len      = 2;
    snk->pos_x[0] = MATRIX_WIDTH / 2;
    snk->pos_y[0] = (MATRIX_HEIGHT / 2) - 1; // one up for snake's body

    snk->pos_x[1] = MATRIX_WIDTH / 2;
    snk->pos_y[1] = MATRIX_HEIGHT / 2; // one up for snake's body

    return true;
}

void Game_Snake_input(Game* g, char k)
{

    Game_Snake* snk = (Game_Snake*)g->state;

    // TODO: don't let a snake go "into" it's head

    switch (k) {
    case '2':
        snk->dy = -1;
        break;
    case '8':
        if (snk->dy >= 0) {
            snk->dy = 1;
        }
        break;
    case '4':
        snk->dx = -1;
        break;
    case '6':
        snk->dx = 1;
        break;
    case '5':
        snk->dx = 0;
        snk->dy = 0;
        break;
    }
}

bool Game_Snake_update(Game* g)
{
    Game_Snake* snk = (Game_Snake*)g->state;

    // TODO: update head, then all subsequent cells get the value of the cell in front of them
    i8 head_x = ;
    i8 head_y = ;

    for (u8 i = 0; i < snk->len; i++) {
    }
}

void Game_Snake_draw(const Game* g) {}


Game game_snake = {.name   = "SNAKE",
                   .init   = Game_Snake_init,
                   .input  = Game_Snake_input,
                   .update = Game_Snake_update,
                   .draw   = Game_Snake_draw};
