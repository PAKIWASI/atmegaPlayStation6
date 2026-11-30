
#include "arena.h"
#include "common.h"
#include "game.h"
#include "gfx.h"
#include "keypad.h"
#include "matrix.h"

#include <stdio.h>


#define MAX_SNAKE 32

// pos_x,pos_y contain the x,y cords of the snake's whole body
// index 0 is the head and len - 1 is the tail
typedef struct {
    i8   pos_x[MAX_SNAKE];
    i8   pos_y[MAX_SNAKE];
    i8   dx, dy;
    u8   len;
    bool start;
    bool blink; // for head
    bool over;
    // TODO: apples? score? we do this later after mvoement test
} Game_Snake;


static inline void grow_snake(Game_Snake* snk, u8 size) {}

// TODO:
static inline void spawn_apple(u8 size);

// TODO: draw score? maybe reserve one module for 2 digit score?


bool Game_Snake_init(Game* g)
{
    if (!g->store) {
        return false;
    }
    g->state = Arena_alloc(g->store, sizeof(Game_Snake));
    if (!g->state) {
        return false;
    }

    g->tick_ms = 300;

    Game_Snake* snk = (Game_Snake*)g->state;
    snk->dx         = 0;
    snk->dy         = -1;    // snake facing up
    snk->start      = false; // start still
    snk->blink      = false; // display
    snk->over       = false; // game over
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

    // if game over, you can press 'C' to start again
    if (snk->over) {
        if (k == 'C') {
            Arena_clear(g->store);
            if (g->init(g)) {
                keypad_flush();
            }
        }
        return;
    }

    switch (k) {
    case '2':
        // if snake is facing down, it can't go up
        if (snk->dy <= 0) {
            snk->dy = -1;
            snk->dx = 0;
        }
        break;
    case '8':
        // if snake is facing up, it can't go down
        if (snk->dy >= 0) {
            snk->dy = 1;
            snk->dx = 0;
        }
        break;
    case '4':
        // if snake is facing left, can't go right
        if (snk->dx <= 0) {
            snk->dx = -1;
            snk->dy = 0;
        }
        break;
    case '6':
        // if snake is facing right, it can't go left
        if (snk->dx >= 0) {
            snk->dx = 1;
            snk->dy = 0;
        }
        break;
    case '5':
        snk->start = false;
        // no break on '5' so we just return
    default: // non-registered char: just return
        return;
    }
    snk->start = true; // start moving on 2846
}

bool Game_Snake_update(Game* g)
{
    Game_Snake* snk = (Game_Snake*)g->state;
    if (!snk->start) {
        return true; // not started
    }

    // save the old head
    i8 old_x = snk->pos_x[0];
    i8 old_y = snk->pos_y[0];
    // for swaping
    i8 temp_x;
    i8 temp_y;
    // update head
    snk->pos_x[0] += snk->dx;
    snk->pos_y[0] += snk->dy;

    // update the body
    for (u8 i = 1; i < snk->len; i++) {
        // save in temp
        temp_x = snk->pos_x[i];
        temp_y = snk->pos_y[i];
        // update with value of the preceding cell
        snk->pos_x[i] = old_x;
        snk->pos_y[i] = old_y;
        // update old_x/y for the next iter
        old_x = temp_x;
        old_y = temp_y;
    }

    // get current head position
    old_x = snk->pos_x[0];
    old_y = snk->pos_y[0];

    // dead if you hit the wall
    if (old_x < 0 || old_x >= MATRIX_WIDTH || //
        old_y < 0 || old_y >= MATRIX_HEIGHT) {
        goto end_round;
    }

    // dead if you go into your body
    for (u8 i = 1; i < snk->len; i++) {
        if (snk->pos_x[i] == old_x && snk->pos_y[i] == old_y) {
            goto end_round;
        }
    }

    return true;

end_round:
    snk->over  = true;
    snk->start = false;
    return true;

}

void Game_Snake_draw(const Game* g)
{
    Game_Snake* snk = (Game_Snake*)g->state;

    matrix_clear();

    if (snk->over) {
        // if game over, draw the over screen over whatever is already drawn
        char text[16] = {0};
        snprintf(text, 16, "OVER:%u", snk->len);
        gfx_text((MATRIX_WIDTH - gfx_text_width(text)) / 2, 1, text);
        return;
    }

    // draw head
    if (!snk->blink) {
        matrix_set(snk->pos_x[0], snk->pos_y[0], true);
    }
    snk->blink = !snk->blink;

    // draw body
    for (u8 i = 1; i < snk->len; i++) {
        matrix_set(snk->pos_x[i], snk->pos_y[i], true);
    }
}


Game game_snake = {.name   = "SNAKE",
                   .init   = Game_Snake_init,
                   .input  = Game_Snake_input,
                   .update = Game_Snake_update,
                   .draw   = Game_Snake_draw};
