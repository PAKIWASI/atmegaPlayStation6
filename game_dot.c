#include "arena.h"
#include "common.h"
#include "game.h"
#include "matrix.h"


typedef struct {
    u8 x, y;   // position
    i8 dx, dy; // speed xplier (negative reverses direction)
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
    // put dot in middle
    dot->x = MATRIX_WIDTH / 2;
    dot->y = MATRIX_HEIGHT / 2;
    // stopped
    dot->dx = 0;
    dot->dy = 0;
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
        dot->dy = -1;
        break;
    case '8':
        dot->dy = 1;
        break;
    case '4':
        dot->dx = -1;
        break;
    case '6':
        dot->dx = 1;
        break;
    case '5':
        dot->dx = 0;
        dot->dy = 0;
        break;
    }
}

bool Game_Dot_update(Game* g)
{
    Game_Dot* dot = (Game_Dot*)g->state;

    // advance the state
    // the direction depends on the sign of dx, dy
    // magnetude can control speed

    dot->x += dot->dx; 
    dot->y += dot->dy;

    // TODO: bouncing walls
    if (dot->x <= 0 || dot->x >= MATRIX_WIDTH - 1) {
        dot->dx *= -1;
    }
    if (dot->y < 0 || dot->y >= MATRIX_HEIGHT - 1) {
        dot->dy *= -1;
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
    .name = "DOT", .init = Game_Dot_init, .input = Game_Dot_input, .update = Game_Dot_update, .draw = Game_Dot_draw //
};
Game game_dot2 = {
    .name = "DOT-2", .init = Game_Dot_init, .input = Game_Dot_input, .update = Game_Dot_update, .draw = Game_Dot_draw //
};
Game game_dot3 = {
    .name = "DOT-3", .init = Game_Dot_init, .input = Game_Dot_input, .update = Game_Dot_update, .draw = Game_Dot_draw //
};



