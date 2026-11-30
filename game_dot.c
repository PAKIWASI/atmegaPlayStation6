#include "arena.h"
#include "common.h"
#include "game.h"
#include "matrix.h"


typedef enum {
    DIR_NONE = 0,
    DIR_UP,   //
    DIR_DOWN, //
    DIR_LEFT, //
    DIR_RIGHT
} DIR;

typedef struct {
    u8  x, y; // position
    DIR d;
} Game_Dot;



bool Game_Dot_init(Game* g)
{
    if (!g->store) {
        return false; // no arena configured
    }
    if (!g->name) {
        return false;
    }
    // set game's state
    g->state = Arena_alloc(g->store, sizeof(Game_Dot));
    if (!g->state) {
        return false;
    }

    Game_Dot* dot = (Game_Dot*)g->state;
    dot->x        = MATRIX_WIDTH / 2; // middle
    dot->y        = MATRIX_HEIGHT / 2;
    dot->d        = DIR_NONE;
    // 30 frames per second (1000ms) then 33.33 ms for one frame
    g->tick_ms = 33;

    matrix_clear();
    return true;
}

void Game_Dot_input(Game* g, char k)
{
    Game_Dot* dot = (Game_Dot*)g->state;

    switch (k) {
    case '2':
        dot->d = DIR_UP;
        break;
    case '8':
        dot->d = DIR_DOWN;
        break;
    case '4':
        dot->d = DIR_LEFT;
        break;
    case '6':
        dot->d = DIR_RIGHT;
        break;
    case '5':
        dot->d = DIR_NONE;
        break;
    }
}

bool Game_Dot_update(Game* g)
{
    Game_Dot* dot = (Game_Dot*)g->state;

    switch (dot->d) {
    case DIR_UP:
        if (dot->y > 0) {
            dot->y--;
        }
        break;
    case DIR_DOWN:
        if (dot->y < MATRIX_HEIGHT - 1) {
            dot->y++;
        }
        break;
    case DIR_LEFT:
        if (dot->x > 0) {
            dot->x--;
        }
        break;
    case DIR_RIGHT:
        if (dot->x < MATRIX_WIDTH - 1) {
            dot->x++;
        }
        break;
    case DIR_NONE:
        break;
    }

    return true;
}

void Game_Dot_draw(const Game* g)
{
    matrix_clear();
    Game_Dot* dot = (Game_Dot*)g->state;
    matrix_set(dot->x, dot->y, true);
}

Game game_dot = {
    .name = "DOT", .init = Game_Dot_init, .input = Game_Dot_input, .update = Game_Dot_update, .draw = Game_Dot_draw};
Game game_dot2 = {
    .name = "DOT-2", .init = Game_Dot_init, .input = Game_Dot_input, .update = Game_Dot_update, .draw = Game_Dot_draw};
Game game_dot3 = {
    .name = "DOT-3", .init = Game_Dot_init, .input = Game_Dot_input, .update = Game_Dot_update, .draw = Game_Dot_draw};
