#include "arena.h"
#include "common.h"
#include "game.h"
#include "keypad.h"
#include "matrix.h"



typedef struct {
    u8 x, y; // position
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
    dot->x        = WIDTH / 2; // middle
    dot->y        = HEIGHT / 2;
    // if 10 frames per second (1000ms) then 100 ms for one frame
    g->tick_ms = 100;

	matrix_clear();
    return true;
}

void Game_Dot_on_key(Game* g, char key)
{
    Game_Dot* dot = (Game_Dot*)g->state;

    switch (key) {
    case '2': // up
        if (dot->y > 0) {
            dot->y--;
        }
        break;
    case '8': // down
        if (dot->y < HEIGHT - 1) {
            dot->y++;
        }
        break;
    case '4': // left
        if (dot->x > 0) {
            dot->x--;
        }
        break;
    case '6': // right
        if (dot->x < WIDTH - 1) {
            dot->x++;
        }
        break;
    }
}

bool Game_Dot_update(Game* g)
{
    matrix_clear(); // TODO: left for "drawing effect"
    Game_Dot* dot = (Game_Dot*)g->state;
    matrix_set(dot->x, dot->y, true);
    return true;
}

Game game_dot  = (Game){.name = "DOT", .init = Game_Dot_init, .on_key = Game_Dot_on_key, .update = Game_Dot_update};
Game game_dot2 = (Game){.name = "DOT-2", .init = Game_Dot_init, .on_key = Game_Dot_on_key, .update = Game_Dot_update};
