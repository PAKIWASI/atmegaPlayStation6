/*
    Asteroids.
    You are a ship (a dot with a nose pixel that shows where it points) floating in space.
    Everything wraps around the edges of the screen.
    Controls: 4 = turn left, 6 = turn right (45 degrees at a time), 2 = thrust, 5 = fire
    Hold 4, 6 or 2 to keep turning / accelerating. The ship keeps drifting, but slows down by itself.
    Shoot the rocks. A big rock breaks into two medium ones, a medium one into two small ones.
    Clear all the rocks to get to the next wave. Touching a rock costs a life, you have 3.
    Press C to play again after GAME OVER or D to go back to the menu, # to pause.
*/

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


// update() runs 20 times per second
#define TICK_MS 50

#define MAX_ROCKS       16 // 4 big rocks that were all broken down to the smallest size is the most we can have
#define MAX_START_ROCKS 4  // big rocks in the later waves
#define MAX_BULLETS     3
#define BULLET_LIFE     12 // ticks a bullet flies for. Bullets move 1 pixel per tick
#define START_LIVES     3

// Positions and speeds of the ship and the rocks are fixed point: 1 pixel = 16 units.
// The screen is tiny, so without this everything would move in huge jumps
#define FP_SHIFT 4
#define WORLD_W  (MATRIX_WIDTH << FP_SHIFT)
#define WORLD_H  (MATRIX_HEIGHT << FP_SHIFT)

#define THRUST       2  // speed added by one thrust push (units per tick)
#define THRUST_EVERY 2  // ticks between pushes while 2 is held
#define MAX_SPEED    8  // fastest the ship can go on each axis
#define DRAG_EVERY   6  // every this many ticks the ship's speed drops by 1 toward 0
#define ROTATE_EVERY 3  // ticks between 45 degree turns while 4 or 6 is held
#define INVULN_TICKS 40 // ticks the ship can't be hit after it comes back (it blinks)
#define MSG_TICKS    30 // how long the WAVE and LIVES screens stay


typedef enum {
    ST_PLAY,
    ST_RESPAWN, // lost a life, showing how many are left. Everything is frozen
    ST_WAVE,    // new wave, showing its number. Everything is frozen
    ST_GAMEOVER,
} STATE;

// Rock sizes are also the size in pixels: 1 = 1x1, 2 = 2x2, 3 = 3x3. 0 would be no rock
typedef struct {
    i16 x, y;   // top-left corner, fixed point
    i8  vx, vy; // speed in units per tick
    u8  size;
} Rock;

typedef struct {
    i8 x, y;   // in pixels, not fixed point. Bullets are fast enough to not need it
    i8 dx, dy; // direction: -1, 0 or 1 on each axis
    u8 life;   // ticks left. 0 means this slot is free
} Bullet;

typedef struct {
    i16    x, y;       // ship position, fixed point. The ship is a single pixel
    i8     vx, vy;     // ship speed, units per tick
    u8     heading;    // 0 = up, then every +1 is 45 degrees clockwise (see DIR_X and DIR_Y)
    u8     invuln;     // ticks left of being unhittable
    u8     thrust_cnt; // counters to pace thrust, turning and drag
    u8     rotate_cnt;
    u8     drag_cnt;
    u8     lives;
    u8     wave;
    u8     timer; // ticks left of the WAVE / LIVES screen
    u16    score;
    bool   fire; // set by input(), consumed and cleared by update()
    STATE  state;
    u8     num_rocks;
    Rock   rocks[MAX_ROCKS];
    Bullet bullets[MAX_BULLETS];
} Asteroids;

static Asteroids ast;


// The 8 directions the ship can point, in the order of `heading`: up, up-right, right, down-right, down, ...
static const i8 DIR_X[8] PROGMEM = {0, 1, 1, 1, 0, -1, -1, -1};
static const i8 DIR_Y[8] PROGMEM = {-1, -1, 0, 1, 1, 1, 0, -1};


static inline i8 dir_x(u8 h)
{
    return (i8)pgm_read_byte(&DIR_X[h]);
}

static inline i8 dir_y(u8 h)
{
    return (i8)pgm_read_byte(&DIR_Y[h]);
}

// keep a fixed point position on the screen. Speeds are small, so being off by one screen at most is all we handle
static i16 wrap_fp(i16 v, i16 size)
{
    if (v < 0) {
        return v + size;
    }
    if (v >= size) {
        return v - size;
    }
    return v;
}

// same thing for a pixel position
static i8 wrap_px(i8 v, i8 size)
{
    if (v < 0) {
        return v + size;
    }
    if (v >= size) {
        return v - size;
    }
    return v;
}

static inline i8 ship_px(void)
{
    return ast.x >> FP_SHIFT;
}

static inline i8 ship_py(void)
{
    return ast.y >> FP_SHIFT;
}

// Does the rock cover the pixel (px, py)?
// Rocks wrap around the edges, so the plain Rect checks from collision.h won't work.
// Instead we measure how far the pixel is from the rock's corner, going right and down, wrapping around the screen
static bool rock_covers(const Rock* r, i8 px, i8 py)
{
    i8 dx = px - (r->x >> FP_SHIFT);
    i8 dy = py - (r->y >> FP_SHIFT);
    if (dx < 0) {
        dx += MATRIX_WIDTH;
    }
    if (dy < 0) {
        dy += MATRIX_HEIGHT;
    }
    return dx < r->size && dy < r->size;
}

// make a rock of this size with a random speed. Small rocks are faster. It never stands still
static void spawn_rock(u8 size, i16 x, i16 y)
{
    if (ast.num_rocks == MAX_ROCKS) {
        return;
    }
    Rock* r = &ast.rocks[ast.num_rocks++];
    r->size = size;
    r->x    = x;
    r->y    = y;

    i8 max = 5 - size; // size 3 = 2, size 2 = 3, size 1 = 4 units per tick
    do {
        r->vx = (rand() % (2 * max + 1)) - max;
        r->vy = (rand() % (2 * max + 1)) - max;
    } while (r->vx == 0 && r->vy == 0);
}

// a rock was shot: score it, remove it, and if it is not the smallest size, replace it with two smaller ones
static void break_rock(u8 i)
{
    Rock r = ast.rocks[i];

    ast.score += 4 - r.size; // small rocks are harder to hit, they give more points

    // swap delete: the last rock takes this rock's place
    ast.rocks[i] = ast.rocks[--ast.num_rocks];

    if (r.size > 1) {
        u8 before = ast.num_rocks;
        spawn_rock(r.size - 1, r.x, r.y);
        spawn_rock(r.size - 1, r.x, r.y);
        // fly apart, the second one goes the opposite way of the first one
        if (ast.num_rocks == before + 2) {
            Rock* a = &ast.rocks[before];
            Rock* b = &ast.rocks[before + 1];
            b->vx   = -a->vx;
            b->vy   = -a->vy;
        }
    }
}

// start the next wave: big rocks that start far away from the ship
static void start_wave(void)
{
    ast.wave++;
    ast.num_rocks = 0;

    u8 n = ast.wave + 1; // wave 1 = 2 rocks
    if (n > MAX_START_ROCKS) {
        n = MAX_START_ROCKS;
    }
    for (u8 i = 0; i < n; i++) {
        // 10 to 21 columns to the right of the ship (wrapping), on any row
        i16 x = (ship_px() + 10 + rand() % 12) % MATRIX_WIDTH;
        i16 y = rand() % MATRIX_HEIGHT;
        spawn_rock(3, x << FP_SHIFT, y << FP_SHIFT);
    }

    ast.timer = MSG_TICKS;
    ast.state = ST_WAVE;
}

// put the ship back in the middle, standing still, and blinking for a while
static void respawn_ship(void)
{
    ast.x          = WORLD_W / 2;
    ast.y          = WORLD_H / 2;
    ast.vx         = 0;
    ast.vy         = 0;
    ast.heading    = 0;
    ast.invuln     = INVULN_TICKS;
    ast.thrust_cnt = 0;
    ast.rotate_cnt = 0;
    ast.drag_cnt   = 0;
    ast.fire       = false;
    memset(ast.bullets, 0, sizeof(ast.bullets));
}

// shoot from the nose of the ship, if there is a free bullet
static void fire_bullet(void)
{
    for (u8 i = 0; i < MAX_BULLETS; i++) {
        Bullet* b = &ast.bullets[i];
        if (b->life == 0) {
            b->dx   = dir_x(ast.heading);
            b->dy   = dir_y(ast.heading);
            b->x    = wrap_px(ship_px() + b->dx, MATRIX_WIDTH);
            b->y    = wrap_px(ship_py() + b->dy, MATRIX_HEIGHT);
            b->life = BULLET_LIFE;
            return;
        }
    }
}

// lower speed toward 0 by 1
static i8 slow_down(i8 v)
{
    if (v > 0) {
        return v - 1;
    }
    if (v < 0) {
        return v + 1;
    }
    return 0;
}

// speed limit on one axis
static i8 clamp_speed(i8 v)
{
    if (v > MAX_SPEED) {
        return MAX_SPEED;
    }
    if (v < -MAX_SPEED) {
        return -MAX_SPEED;
    }
    return v;
}

// polls the held keys: turning and thrust
static void steer_ship(void)
{
    bool left  = keypad_is_down('4');
    bool right = keypad_is_down('6');

    // turn right away on the first tick, then every ROTATE_EVERY ticks while held
    if (left != right) {
        if (ast.rotate_cnt == 0) {
            ast.heading = (ast.heading + (right ? 1 : 7)) & 7; // +7 is -1 without going negative
        }
        if (++ast.rotate_cnt >= ROTATE_EVERY) {
            ast.rotate_cnt = 0;
        }
    } else {
        ast.rotate_cnt = 0;
    }

    // same pacing for the thrust: push the ship the way it points
    if (keypad_is_down('2')) {
        if (ast.thrust_cnt == 0) {
            ast.vx = clamp_speed(ast.vx + dir_x(ast.heading) * THRUST);
            ast.vy = clamp_speed(ast.vy + dir_y(ast.heading) * THRUST);
        }
        if (++ast.thrust_cnt >= THRUST_EVERY) {
            ast.thrust_cnt = 0;
        }
    } else {
        ast.thrust_cnt = 0;
    }

    // there is no air in space, but it makes the ship controllable on a screen this small
    if (++ast.drag_cnt >= DRAG_EVERY) {
        ast.drag_cnt = 0;
        ast.vx       = slow_down(ast.vx);
        ast.vy       = slow_down(ast.vy);
    }
}

// Lost a life
static void ship_destroyed(void)
{
    if (--ast.lives == 0) {
        ast.state = ST_GAMEOVER;
    } else {
        ast.timer = MSG_TICKS;
        ast.state = ST_RESPAWN;
    }
}

// the play state of update()
static void play_tick(void)
{
    steer_ship();

    if (ast.fire) {
        ast.fire = false;
        fire_bullet();
    }

    // move the ship
    ast.x = wrap_fp(ast.x + ast.vx, WORLD_W);
    ast.y = wrap_fp(ast.y + ast.vy, WORLD_H);
    if (ast.invuln > 0) {
        ast.invuln--;
    }

    // move the rocks
    for (u8 i = 0; i < ast.num_rocks; i++) {
        Rock* r = &ast.rocks[i];
        r->x    = wrap_fp(r->x + r->vx, WORLD_W);
        r->y    = wrap_fp(r->y + r->vy, WORLD_H);
    }

    // move the bullets and see what they hit
    for (u8 i = 0; i < MAX_BULLETS; i++) {
        Bullet* b = &ast.bullets[i];
        if (b->life == 0) {
            continue;
        }
        b->life--;
        b->x = wrap_px(b->x + b->dx, MATRIX_WIDTH);
        b->y = wrap_px(b->y + b->dy, MATRIX_HEIGHT);

        for (u8 j = 0; j < ast.num_rocks; j++) {
            if (rock_covers(&ast.rocks[j], b->x, b->y)) {
                break_rock(j); // this changes the rock list, so stop looking at it right after
                b->life = 0;
                break;
            }
        }
    }

    // all rocks gone: next wave
    if (ast.num_rocks == 0) {
        start_wave();
        return;
    }

    // a rock hit the ship
    if (ast.invuln == 0) {
        for (u8 i = 0; i < ast.num_rocks; i++) {
            if (rock_covers(&ast.rocks[i], ship_px(), ship_py())) {
                ship_destroyed();
                return;
            }
        }
    }
}


void Game_Asteroids_init(Game* g)
{
    memset(&ast, 0, sizeof(Asteroids));

    g->tick_ms = TICK_MS;

    srand((unsigned)millis()); // unsigned is 16 bits on AVR

    ast.lives = START_LIVES;
    respawn_ship();
    ast.invuln = 0; // no need to blink at the very start, the first wave screen gives you time
    start_wave();

    matrix_clear();
}

void Game_Asteroids_input(Game* g, char k)
{
    // if game over, you can press 'C' to start again
    if (ast.state == ST_GAMEOVER) {
        if (k == 'C') {
            g->init(g);
            keypad_flush();
        }
        return;
    }

    // turning and thrust are polled in update(), fire is a single press so it is remembered here
    if (k == '5' && ast.state == ST_PLAY) {
        ast.fire = true;
    }
}

bool Game_Asteroids_update(Game* g)
{
    (void)g;

    switch (ast.state) {
    case ST_PLAY:
        play_tick();
        break;

    case ST_RESPAWN:
    case ST_WAVE:
        // frozen, just count down the message
        if (--ast.timer == 0) {
            if (ast.state == ST_RESPAWN) {
                respawn_ship();
            }
            ast.state = ST_PLAY;
        }
        break;

    case ST_GAMEOVER:
        break;
    }
    return true;
}

void Game_Asteroids_draw(const Game* g)
{
    (void)g;
    matrix_clear();

    // the message screens: one line of text, centered
    char text[16] = {0};
    if (ast.state == ST_GAMEOVER) {
        // the screen only fits OVER: and 3 digits
        snprintf(text, 16, "OVER:%u", ast.score > 999 ? 999 : ast.score);
    } else if (ast.state == ST_WAVE) {
        snprintf(text, 16, "WAVE %u", ast.wave);
    } else if (ast.state == ST_RESPAWN) {
        snprintf(text, 16, "LIVES %u", ast.lives);
    }
    if (text[0]) {
        gfx_text((MATRIX_WIDTH - gfx_text_width(text)) / 2, 1, text);
        return;
    }

    // rocks: filled squares. Each pixel wraps on its own, so a rock can be split by an edge
    for (u8 i = 0; i < ast.num_rocks; i++) {
        const Rock* r  = &ast.rocks[i];
        u8          rx = r->x >> FP_SHIFT;
        u8          ry = r->y >> FP_SHIFT;
        for (u8 j = 0; j < r->size; j++) {
            for (u8 k = 0; k < r->size; k++) {
                matrix_set((rx + k) % MATRIX_WIDTH, (ry + j) % MATRIX_HEIGHT, true);
            }
        }
    }

    // bullets
    for (u8 i = 0; i < MAX_BULLETS; i++) {
        if (ast.bullets[i].life > 0) {
            matrix_set(ast.bullets[i].x, ast.bullets[i].y, true);
        }
    }

    // ship: the body pixel plus the nose pixel. Blinks while it can't be hit
    if (ast.invuln == 0 || (ast.invuln & 2)) {
        matrix_set(ship_px(), ship_py(), true);
        matrix_set(wrap_px(ship_px() + dir_x(ast.heading), MATRIX_WIDTH),
                   wrap_px(ship_py() + dir_y(ast.heading), MATRIX_HEIGHT), true);
    }
}

Game game_asteroids = {.name   = "ASTRO",
                       .init   = Game_Asteroids_init,
                       .input  = Game_Asteroids_input,
                       .update = Game_Asteroids_update,
                       .draw   = Game_Asteroids_draw};
