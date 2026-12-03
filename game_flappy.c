

#include "collision.h"
#include "common.h"


#define MAX_PIPES 8 // max number of pipes on the screen


typedef struct {
    i8   x, y;   // position on screen
    i8   dx, dy; // TODO: idk
    i8   ax, ay;
    Rect pipes[MAX_PIPES];
    u8   score;
} Flappy;


/*
    Going for something that looks like a plane, or a boat or something
        010
        111
*/
static const u8 SPRITE[2] PROGMEM = {0b00000101, 0b00000111};
