#include "arena.h"
#include "common.h"

// TODO: just for NULL, memcpy and strlen
#include <string.h>


void Arena_create(Arena* a, u8* stk_arr, u16 cap)
{
    a->base = stk_arr;
    a->off  = 0;
    a->cap  = cap;
}

void Arena_destroy(Arena* a)
{
    a->base = NULL;
}

void* Arena_alloc(Arena* a, u16 size)
{
    if (!a || !a->base || a->cap - a->off < size) {
        return NULL;
    }

    u8* ptr = a->base + a->off;
    a->off += size;

    return ptr;
}

const char* Arena_alloc_str(Arena* a, const char* str)
{
    u16 len = strlen(str);
    u8* ptr = Arena_alloc(a, len + 1); // + 1 for NUL TERM
    if (ptr == NULL) {
        return NULL;
    }
    memcpy(ptr, str, len + 1);
    return (const char*)ptr;
}

u16 Arena_mark(Arena* a)
{
    if (a && a->base) {
        return a->off;
    }
    return 0;
}

void Arena_to_mark(Arena* a, u16 mark)
{
    if (a && a->base && a->off > mark) {
        a->off = mark;
    }
}

void Arena_clear(Arena* a)
{
    if (a && a->base) {
        a->off = 0;
    }
}
