
/*
  Timer0 hardware fires an interrupt every 1 ms, the interrupt increments a counter, and millis() lets the rest of your program read it.
*/

#ifndef TIMER_H
#define TIMER_H

#include "common.h"

// call before sei()
void timer_init(void);

// wraps after ~49 days
u32 millis(void);


#endif // TIMER_H
