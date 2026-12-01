/*
  AABB (axis-aligned bounding box) collision for the matrix.
  Header-only, so nothing to add to the build.

  A Rect is a box with its top-left corner at (x, y) and size w x h pixels.
  A 1x1 Rect is a single pixel (e.g. the dot or a ball)
*/

#ifndef COLLISION_H
#define COLLISION_H

#include "common.h"

typedef struct {
    i8 x, y; // top-left corner
    u8 w, h; // size in pixels
} Rect;

/*
  Two boxes overlap only if they overlap on BOTH axes.
  On one axis they overlap when each box starts before the other one ends.
  Edges that merely touch do NOT count (a at x=0,w=2 and b at x=2 don't overlap).
  The math is done in i16 so x + w can't overflow an 8-bit value.
*/
static inline bool aabb_overlap(Rect a, Rect b)
{
    return (i16)a.x < (i16)b.x + b.w && //
           (i16)a.x + a.w > (i16)b.x && //
           (i16)a.y < (i16)b.y + b.h && //
           (i16)a.y + a.h > (i16)b.y;
}

// Is the single point (px, py) inside rect r?
static inline bool aabb_contains(Rect r, i8 px, i8 py)
{
    return px >= r.x && px < (i16)r.x + r.w && //
           py >= r.y && py < (i16)r.y + r.h;
}



#endif // COLLISION_H
