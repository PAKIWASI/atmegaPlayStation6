/*
    Flappy Bird.
    The bird only moves VERTICALLY. The pipes move HORIZONTALLY.
    Every pipe is the same width and every opening is the same height.
    Only the distance between pipes and the position of the opening are random.
    Press 2 or 5 to flap, the first flap starts the game. The pipes get faster as your score goes up.
    Hitting a pipe or the floor results in GAME OVER (the ceiling just stops the bird).
    Press C to play again or D to go back to the menu, # to pause.
*/

#include "collision.h"
#include "common.h"
#include "game.h"
#include "gfx.h"
#include "keypad.h"
#include "matrix.h"
#include "timer.h"

#include <avr/pgmspace.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


// update() runs 25 times per second
#define TICK_MS 40

#define MAX_PIPES  8  // max number of pipes on the screen
#define PIPE_W     2  // every pipe is this wide
#define OPENING_H  4  // every opening is this tall
#define DIST_MIN   7  // fewest empty columns between two pipes
#define DIST_MAX   13 // most empty columns between two pipes
#define PIPE_SPEED 1  // pixels the pipes move every time they step
#define FIRST_PIPE 24 // column of the first pipe, so you don't wait for it to come from the far edge

// The pipes step once every `pipe_every` ticks, lower = faster.
// It starts at PIPE_EVERY_START and drops by one every SPEEDUP_SCORE points, down to PIPE_EVERY_MIN
#define PIPE_EVERY_START 6
#define PIPE_EVERY_MIN   4
#define SPEEDUP_SCORE    6

#define BIRD_POS_X 10
#define BIRD_W     2
#define BIRD_H     1

// The bird's y and vy are fixed point: 1 pixel = 16 units. The screen is only 8 pixels tall,
// whole pixels would make the bird jump around, this lets gravity be a small smooth number
#define FP_SHIFT 4
// lowest y the bird can have: sitting on the bottom row. Going past it (+ grace) means hitting the floor
#define FLOOR_Y      ((MATRIX_HEIGHT - BIRD_H) << FP_SHIFT)
#define START_Y      (((MATRIX_HEIGHT - BIRD_H) / 2) << FP_SHIFT)
#define MAX_FALL     16 // fastest the bird can fall, in units per tick
#define GRAVITY      1
#define JUMP_IMPULSE 7
#define HIT_MARGIN   6  // subpixel grace (6/16 px) when grazing pipe edges or the floor


typedef enum {
    ST_READY,    // waiting for the first flap, nothing moves
    ST_FLAPPING, // playing
    ST_GAMEOVER,
} STATE;

typedef struct {
    i8   x;      // left column of the pipe, goes negative as it slides off the left edge
    u8   open_y; // row of the top of the opening. The pipe fills everything above and below it
    bool scored; // set once the bird got past it, so it only counts once
} Pipe;

typedef struct {
    i16   y;            // vertical position on screen, fixed point. x never changes.
    i16   vy;           // vertical velocity, fixed point. negative is up
    u8    score;        // pipes passed
    u8    gravity;      // units/tick^2, added to vy each tick. bigger = snappier fall
    u8    jump_impulse; // units/tick, ASSIGNED to vy on flap. bigger = higher jump
    u8    pipe_every;   // ticks between pipe steps. smaller = faster pipes
    u8    pipe_cnt;     // ticks since the pipes last stepped
    u8    last_pipe;    // pixels the pipes moved since the newest pipe spawned
    u8    next_dist;    // empty columns to leave between the newest pipe and the next one
    u8    num_pipes;
    STATE state;
    Pipe  pipes[MAX_PIPES]; // index 0 is the oldest (leftmost) pipe
} Flappy;

static Flappy flp;


/*
    2-dot horizontal bird:
        11
    gfx_sprite_P wants bit 7 = leftmost pixel, so a 2-wide row sits in the top 2 bits
*/
static const u8 SPRITE[1] PROGMEM = {0b11000000};


// add a pipe with its left edge at column x. Also picks the opening and how far away the next pipe will be
static void spawn_pipe(i8 x)
{
    if (flp.num_pipes == MAX_PIPES) {
        return;
    }
    Pipe* p   = &flp.pipes[flp.num_pipes++];
    p->x      = x;
    p->open_y = rand() % (MATRIX_HEIGHT - OPENING_H + 1); // top of the opening: 0 up to the lowest that still fits
    p->scored = false;

    flp.last_pipe = 0;
    flp.next_dist = DIST_MIN + rand() % (DIST_MAX - DIST_MIN + 1);
}

// The solid part of the pipe above the opening
static inline Rect pipe_top(const Pipe* p)
{
    return (Rect){p->x, 0, PIPE_W, p->open_y};
}

// The solid part of the pipe below the opening
static inline Rect pipe_bottom(const Pipe* p)
{
    u8 y = p->open_y + OPENING_H;
    return (Rect){p->x, y, PIPE_W, MATRIX_HEIGHT - y};
}

static bool bird_hits_pipe(void)
{
    // Check only the trailing dot horizontally (lets the nose lightly graze a pipe face)
    // and inset vertically by HIT_MARGIN subpixels so barely clipping an opening edge is forgiven
    i8   y_top = (i8)((flp.y + HIT_MARGIN) >> FP_SHIFT);
    i8   y_bot = (i8)((flp.y > HIT_MARGIN ? flp.y - HIT_MARGIN : 0) >> FP_SHIFT);
    Rect b_top = {BIRD_POS_X, y_top, 1, BIRD_H};
    Rect b_bot = {BIRD_POS_X, y_bot, 1, BIRD_H};

    for (u8 i = 0; i < flp.num_pipes; i++) {
        if (aabb_overlap(b_top, pipe_top(&flp.pipes[i])) ||
            aabb_overlap(b_bot, pipe_bottom(&flp.pipes[i]))) {
            return true;
        }
    }
    return false;
}

// move every pipe one step to the left, then spawn, recycle and score
static void step_pipes(void)
{
    for (u8 i = 0; i < flp.num_pipes; i++) {
        flp.pipes[i].x -= PIPE_SPEED;
    }
    flp.last_pipe += PIPE_SPEED;

    // oldest pipe is completely off the left edge: delete it, the rest shift down by one
    if (flp.num_pipes > 0 && flp.pipes[0].x + PIPE_W <= 0) {
        flp.num_pipes--;
        memmove(&flp.pipes[0], &flp.pipes[1], flp.num_pipes * sizeof(Pipe));
    }

    // time for the next pipe: it comes in just off the right edge
    if (flp.last_pipe >= PIPE_W + flp.next_dist) {
        spawn_pipe(MATRIX_WIDTH);
    }

    // a pipe counts once it is completely behind the bird
    for (u8 i = 0; i < flp.num_pipes; i++) {
        Pipe* p = &flp.pipes[i];
        if (!p->scored && p->x + PIPE_W <= BIRD_POS_X) {
            p->scored = true;
            if (flp.score < 255) {
                flp.score++;
            }
            // speed up every SPEEDUP_SCORE points, but not past PIPE_EVERY_MIN
            u8 faster      = flp.score / SPEEDUP_SCORE;
            u8 max_faster  = PIPE_EVERY_START - PIPE_EVERY_MIN;
            flp.pipe_every = PIPE_EVERY_START - (faster > max_faster ? max_faster : faster);
        }
    }
}


void Game_Flappy_init(Game* g)
{
    memset(&flp, 0, sizeof(Flappy));

    g->tick_ms = TICK_MS;

    flp.y            = START_Y;
    flp.vy           = 0;
    flp.gravity      = GRAVITY;
    flp.jump_impulse = JUMP_IMPULSE;
    flp.pipe_every   = PIPE_EVERY_START;
    flp.state        = ST_READY;

    srand((unsigned)millis()); // unsigned is 16 bits on AVR

    matrix_clear();
}

void Game_Flappy_input(Game* g, char k)
{
    // if game over, you can press 'C' to start again
    if (flp.state == ST_GAMEOVER) {
        if (k == 'C') {
            g->init(g);
            keypad_flush();
        }
        return;
    }

    if (k == '2' || k == '5') {
        if (flp.state == ST_READY) {
            // first flap: start the game with a pipe already on its way
            flp.state = ST_FLAPPING;
            spawn_pipe(FIRST_PIPE);
        }
        flp.vy = -flp.jump_impulse; // jump replaces the velocity, it doesn't add to it
    }
}

bool Game_Flappy_update(Game* g)
{
    (void)g;

    if (flp.state != ST_FLAPPING) {
        return true; // not started or game over
    }

    // gravity changes velocity, velocity changes position
    flp.vy += flp.gravity;
    if (flp.vy > MAX_FALL) {
        flp.vy = MAX_FALL;
    }
    flp.y += flp.vy;

    // ceiling: the bird just stops against it
    if (flp.y < 0) {
        flp.y  = 0;
        flp.vy = 0;
    }
    // floor: dead after passing the grace margin
    if (flp.y > FLOOR_Y + HIT_MARGIN) {
        flp.y     = FLOOR_Y;
        flp.state = ST_GAMEOVER;
        return true;
    }

    // the pipes are slower than the bird, so they only step every few ticks
    if (++flp.pipe_cnt >= flp.pipe_every) {
        flp.pipe_cnt = 0;
        step_pipes();
    }

    if (bird_hits_pipe()) {
        flp.state = ST_GAMEOVER;
    }

    return true;
}

void Game_Flappy_draw(const Game* g)
{
    (void)g;
    matrix_clear();

    if (flp.state == ST_GAMEOVER) {
        // if game over, draw only the over screen
        char text[16] = {0};
        snprintf(text, 16, "OVER:%u", flp.score);
        gfx_text((MATRIX_WIDTH - gfx_text_width(text)) / 2, 1, text);
        return;
    }

    // draw pipes, one column at a time. A pipe can be partly off screen (x is signed) so skip the columns that are
    for (u8 i = 0; i < flp.num_pipes; i++) {
        const Pipe* p = &flp.pipes[i];
        for (u8 c = 0; c < PIPE_W; c++) {
            i8 x = p->x + c;
            if (x < 0 || x >= MATRIX_WIDTH) {
                continue;
            }
            gfx_vline(x, 0, p->open_y, true);                                                 // above the opening
            gfx_vline(x, p->open_y + OPENING_H, MATRIX_HEIGHT - p->open_y - OPENING_H, true); // below
        }
    }

    // draw bird
    gfx_sprite_P(BIRD_POS_X, flp.y >> FP_SHIFT, SPRITE, BIRD_W, BIRD_H);
}

Game game_flappy = {.name   = "FLAPPY",
                    .init   = Game_Flappy_init,
                    .input  = Game_Flappy_input,
                    .update = Game_Flappy_update,
                    .draw   = Game_Flappy_draw};
