#include "timer.h"
#include "common.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/atomic.h>


// timer
static volatile u32 ms;

/*
 Timer0 is an 8-bit hardware counter that counts up on its own. The goal is an interrupt exactly every 1 ms.
 16 MHz / 64 = 250 kHz, so the timer ticks 250,000 times per second, which is 250 ticks per millisecond.
*/
void timer_init(void)
{
    // CTC mode. The timer counts from 0 up to the value in OCR0A, then resets to 0 instead of running to 255.
    TCCR0A = (1 << WGM01);
    TCCR0B = (1 << CS01) | (1 << CS00); // prescaler 64
    OCR0A  = 249;                       // the compare value (0-249)
    TIMSK0 = (1 << OCIE0A);
}

// what to do during the interupt:
// just increment the counter
ISR(TIMER0_COMPA_vect)
{
    ms++;
}

u32 millis(void)
{
    u32 t;
    // A 32-bit read takes 4 instructions on an 8-bit CPU. Without atomic block the
    // ISR can update the value halfway through the read and return garbage
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        t = ms;
    }
    return t;
}
