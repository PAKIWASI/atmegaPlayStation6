#include "keypad.h"
#include "common.h"

#include <avr/io.h>
#include <util/delay.h>


#define ROW_MASK 0xF0 // PD4..PD7 -> bits 4-7 of port D
#define COL_MASK 0x0F // PC0..PC3 -> bits 0-3 of port C
#define Q_SIZE   8    // power of two so index wraps with a mask


// indexed by row * 4 + col, matching physical layout.
static const char keymap[16] = {
    '1', '2', '3', 'A', //
    '4', '5', '6', 'B', //
    '7', '8', '9', 'C', //
    '*', '0', '#', 'D',
};

// state
// Each is a 16-bit bitmap, one bit per key. Bit i corresponds to keymap[i]
static u16 last_raw; // previous scan
static u16 stable;   // debounced state, bit (row * 4 + col)

// circular buffer. q_head is where the next key is written, q_tail is where the next is read.
static char queue[Q_SIZE];
static u8   q_head, q_tail;


void keypad_init(void)
{
    // Rows idle as inputs with pull-up. A row is driven low only while scanned
    // so two keys pressed in one column never short a high output to a low one

    DDRD &= ~ROW_MASK; // ~0xF0 = 0x0F. clears high bits. PD4..PD7 are input
    PORTD |= ROW_MASK; // write PD4..PD7 high (pull up on)
    DDRC &= ~COL_MASK; // ~0x0F = 0xF0. clears low bits. PC0..PC3 are input
    PORTC |= COL_MASK; // write PC0..PC3 high (pull up on)

    q_head = 0; // empty queue
    q_tail = 0;
}

static void push(char k)
{
    // next write position with wrap around (bit mask instead of %)
    u8 next = (q_head + 1) & (Q_SIZE - 1);
    if (next != q_tail) { // drop the key if the queue is full
        queue[q_head] = k;
        q_head        = next;
    }
}

void keypad_scan(void)
{
    u16 raw = 0;
    // built a fresh 16 bit snapshot, one row at a time
    for (u8 r = 0; r < 4; r++) {
        // PD4 is the constant 4, so this makes a mask for pin PD4, PD5, PD6 or PD7.
        u8 bit = 1 << (PD4 + r); // row base + offset
        // Turn the pull-up off first, then make the pin an output. Because PORT is now 0, the output drives low.
        PORTD &= ~bit;
        DDRD |= bit;
        // let the line settle through the membrane
        _delay_us(5);
        // PINC reads the column pins. Pressed keys connect the column to the low row, so they read 0.
        // ~ flips this so 1 = pressed, and the mask keeps only PC0..PC3.
        u8 cols = (~PINC) & COL_MASK;
        // Places these 4 bits at positions r*4 .. r*4+3
        raw |= (u16)cols << (r * 4);
        // back to input with pull-up
        DDRD &= ~bit;
        PORTD |= bit;
    }

    // Debounce: accept a state only if two scans (10 ms apart) agree
    if (raw == last_raw) {
        // Keys down now that weren't in the old stable state: new presses only
        u16 pressed = raw & ~stable;
        // Update the stable state. This also records releases, so the next press is detected again.
        stable = raw;
        // Queue an event for each new press. last_raw always updates, so a bounce simply fails the next comparison and is ignored.
        for (u8 i = 0; i < 16; i++) {
            if (pressed & (1u << i)) {
                push(keymap[i]);
            }
        }
    }
    last_raw = raw;
}

char keypad_get(void)
{
    if (q_head == q_tail) {
        return 0; // queue empty
    }
    // read oldest
    char k = queue[q_tail];
    q_tail = (q_tail + 1) & (Q_SIZE - 1); // advance tail with wrap around
    return k;
}

// Finds the key's index in keymap, then returns its bit from the debounced state
u8 keypad_is_down(char key)
{
    for (u8 i = 0; i < 16; i++) {
        if (keymap[i] == key) {       // find the char
            return (stable >> i) & 1; // if it's pressed or not
        }
    }
    return 0; // unknown char
}

void keypad_flush(void)
{
    q_tail = q_head; // empty the queue
}    


