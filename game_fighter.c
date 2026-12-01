/*
    2D Fighting Game.
    The Left-side fighter is Armaghan and right side fighter is Ahmed.
    Hitbox is a Rect of WIDTH x HEIGHT
*/

#include "common.h"


// Armaghan: left side fighter: heavy
#define L_WIDTH        3
#define L_HEIGHT       6
#define L_HEALTH       12
#define L_REACH        4  // how far an attack can reach
#define L_DMG          2  // 2x damage for the big guy
#define L_CHIP         1  // chip damage (when blocking)
#define L_KNOCKBACK    2  // 2 pixel knockback
#define L_WALK_EVERY   4  // ticks per pixel walked; lower = faster
#define L_STARTUP      8  // attack ticks: arm pulled back, can't hit
#define L_ACTIVE       3  // attack ticks: hitbox out
#define L_RECOVERY     12 // attack ticks: can't act
#define L_HITSTUN      14 // ticks locked out after being hit
#define L_BACKSTEP     1  // pixels moved by a back tap
#define L_BACKSTEP_LAG 8  // ticks stuck after a back tap
#define L_START_X      ((MATRIX_WIDTH / 2) - (L_WIDTH / 2) - 4)

// M Ahmed: right side figher: light
#define R_WIDTH        3
#define R_HEIGHT       5 // one pixel smaller
#define R_HEALTH       10
#define R_REACH        3
#define R_DMG          1
#define R_CHIP         0 // no chip damage
#define R_KNOCKBACK    1
#define R_WALK_EVERY   2
#define R_STARTUP      3
#define R_ACTIVE       2
#define R_RECOVERY     5
#define R_HITSTUN      8
#define R_BACKSTEP     2
#define R_BACKSTEP_LAG 5
#define R_START_X      (MATRIX_WIDTH - L_START_X - R_WIDTH) // mirror of the left start

// Back button held for <= this many ticks counts as a tap (step back);
// longer is a block with no movement.
#define TAP_TICKS 6

/*
normal:                 block:                  attack:
    010                     010                     010
    111     010             11111     010           1111111     010
    010     111             010 1   11111           010      111111
    010     010             010 1   1 010           010         010
    101     101             101     1 101           101         101
    101     101             101       101           101         101
*/
static const u8 L_SPRITE[L_HEIGHT] PROGMEM = {0b010, 0b111, 0b010, 0b010, 0b101, 0b101};

static const u8 R_SPRITE[R_HEIGHT] PROGMEM = {0b010, 0b111, 0b010, 0b101, 0b101};

typedef enum {
    // Idle on the ground. Also covers walking forward: holding the forward
    // button just moves the fighter while staying in this state, because
    // walking never locks out any other action. Can start an attack, start
    // a block, and can be hit (which sends the fighter to ST_HITSTUN).
    ST_STAND,

    // Short step away from the opponent, entered when the back button is
    // tapped and released quickly (held <= TAP_TICKS). The fighter moves
    // *_BACKSTEP pixels, then is stuck here for *_BACKSTEP_LAG ticks with no
    // input accepted. Can be hit during the lag, which is the cost of
    // retreating. Returns to ST_STAND when the timer runs out.
    ST_BACKWARD,

    // Back button is held. Starts the instant back is pressed, so blocking
    // is never delayed. A hit here does only chip damage (*_CHIP) and a
    // small push, and the fighter stays in this state. When back is released,
    // a short hold (<= TAP_TICKS) goes to ST_BACKWARD, and a long hold goes
    // straight to ST_STAND with no movement. The attack button is ignored.
    ST_BLOCK,

    // A swing in progress, driven by one tick counter in three phases:
    //   startup  - arm pulled back, hitbox off, opponent can react and punish
    //   active   - arm extended, hitbox out, hits at most once per swing
    //   recovery - arm back, hitbox off, fighter can't act (whiffs get punished)
    // The fighter can be hit during any phase, and a hit cancels the swing and
    // goes to ST_HITSTUN. Returns to ST_STAND when recovery ends.
    ST_ATTACK,

    // Just got hit while not blocking. Takes *_DMG, is knocked back by the
    // attacker's *_KNOCKBACK, and loses all input for *_HITSTUN ticks. This is
    // what makes landing a hit worth it, since the attacker gets time to act
    // before the victim can. Returns to ST_STAND when the timer ends.
    ST_HITSTUN,

    // Health reached 0. Ignores all input and can't be hit. The game moves
    // on to the round-over or winner screen from here.
    ST_KO,
} STATE;


typedef struct {
    u8    x; // left edge of the body, in matrix columns
    u8    hp;
    STATE state;
    u8    timer;      // ticks left in ATTACK / BACKWARD / HITSTUN
    u8    phase_tick; // ticks elapsed in the current ATTACK (startup/active/recovery)
    bool  back_held;  // ticks the back button has been held in BLOCK
    bool  hit_landed; // set when the current swing has hit, so it can't hit twice
} Fighter;


static Fighter armaghan = {0}; // left, heavy
static Fighter ahmed    = {0}; // right, light

// TODO: first just display the sprites on screen and move them around
