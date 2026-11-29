/*
  4x4 membrane keypad, debounced, with an event queue
 
  Wiring (keypad pins left to right, looking at the front):
    pins 1-4 = rows R1..R4 -> D4..D7 (PD4..PD7)
    pins 5-8 = cols C1..C4 -> A0..A3 (PC0..PC3)
  No external resistors: internal pull-ups are used

  A 4x4 matrix keypad has 16 buttons but only 8 wires: 4 rows and 4 columns.
  Pressing a key connects its row wire to its column wire. To find which keys are down,
  the code DRIVES ONE ROW LOW AT A TIME AND READS THE COLUMNS: any column that reads LOW has
  a pressed key in that row. Debouncing and a small event queue sit on top.


  Layout:  1 2 3 A
           4 5 6 B
           7 8 9 C
           * 0 # D


 */
#ifndef KEYPAD_H
#define KEYPAD_H

#include "common.h"


// setup pins
void keypad_init(void);
// call every ~10 ms
void keypad_scan(void);
// next newly pressed key, or 0 if none
char keypad_get(void);
// held state, for continuous movement (is this key currently held?)
bool keypad_is_down(char key);
// drop queued events (e.g on game switch)
void keypad_flush(void);



#endif // KEYPAD_H
