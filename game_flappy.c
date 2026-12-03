/*
    Flappy Bird.
    The bird only moves VERTICALLY. The pipes move HORIZONTALLY.
    Pipe width and height is rondomised, so is the distance between pipes
*/
#include "collision.h"
#include "common.h"


#define MAX_PIPES  8 // max number of pipes on the screen
#define PIPE_SPEED 1 // base pipe speed
#define BIRD_POS_X 10


typedef enum {
    ST_READY,
    ST_FLAPPING,
    ST_GAMEOVER,
} STATE;

// TODO: angle for bird rotation?
typedef struct {
    i8    y;  // vertical position on screen. x never changes.
    i8    vy; // vertical velocity
    u8    score;
    u8    gravity;      // px/s^2, added to vy each tick. bigger = snappier fall
    u8    jump_impulse; // px/2, ASSIGNED to vy on flap. bigger = higher jump
    u8    pipe_speed;
    u8    pipe_gap;  // gap between pipes
    u8    last_pipe; // pixels since last pipe crossed
    bool  pipe_scored[MAX_PIPES];
    STATE state;
    Rect  pipes[MAX_PIPES];
    /*
        vy += gravity; (gravity changes velocity)
        y += vy; (velocity changes position)
        jump: vy = jump_impulse
        pipeX -= speed;
        recycle when pipeX + width < 0
        gap = rand(miny, maxY - gapHeight)
        score when bird.x > pipe.x + pipe.w / 2
    */
} Flappy;


/*
    Going for something that looks like a plane, or a boat or something
        010
        111
*/
static const u8 SPRITE[2] PROGMEM = {0b00000101, 0b00000111};
