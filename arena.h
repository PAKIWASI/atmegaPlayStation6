/*
    Storage for game's internal states. Reserves a chunk of the available RAM
    Allocates on demand. Frees everything once when game ends
    Also supports per frame work with marks
    Based on my arena implementation from github.com/PAKIWASI/WCtoolkit
*/

#ifndef ARENA_H
#define ARENA_H

#include "common.h"


typedef struct {
    u8* base; // pointer into RAM where the reserved memory starts
    u16 off;  // how much we have used
    u16 cap;  // totol reserved memory
} Arena;

// total RAM is 2KB, so set it to 512b here
void Arena_create(Arena* a, u8* stk_arr, u16 cap);
// after we are done using
void Arena_destroy(Arena* a);

// allocate size bytes, return ptr to it or NUL on failure
void* Arena_alloc(Arena* a, u16 size);

const char* Arena_alloc_str(Arena* a, const char* str);

// for per frame work: reset after each frame
u16  Arena_mark(Arena* a);
void Arena_to_mark(Arena* a, u16 mark);

// reset the arena (eg when one game ends)
void Arena_clear(Arena* a);


#endif // ARENA_H
