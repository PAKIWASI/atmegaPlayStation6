/*
    2D Fighting Game.
    The Left-side fighter is Armaghan and right side fighter is Ahmed.
    Hitbox is a Rect of WIDTH x HEIGHT
    Left Side controls: 147
    Right Side controls: ABC
*/

#include "common.h"
#include "game.h"
#include "gfx.h"
#include "keypad.h"
#include "matrix.h"

#include <string.h>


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
// TODO: we have keypad_is_down()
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

// TODO: have the attack/block as seperate sprites that i can attach. seperate for left/rigth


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
    STATE state;
    u8    x; // left edge of the body, in matrix columns
    u8    hp;
    u8    timer;      // ticks left in ATTACK / BACKWARD / HITSTUN
    u8    phase_tick; // ticks elapsed in the current ATTACK (startup/active/recovery)
    u8    back_held;  // ticks the back button has been held in BLOCK
    bool  hit_landed; // set when the current swing has hit, so it can't hit twice
} Fighter;

typedef struct {
    Fighter armaghan; // left
    Fighter ahmed;    // rigth
    bool    ko;
} Kushti;

static Kushti kushti = {0};



// TODO: first just display the sprites on screen and move them around


void Game_Fighter_init(Game* g)
{
    memset(&kushti, 0, sizeof(Kushti));

    kushti.armaghan.x     = L_START_X;
    kushti.armaghan.hp    = L_HEALTH;
    kushti.armaghan.state = ST_STAND;

    kushti.ahmed.x     = R_START_X;
    kushti.ahmed.hp    = R_HEALTH;
    kushti.ahmed.state = ST_STAND;

    g->tick_ms = 150;
}

void Game_Fighter_input(Game* g, char k)
{
    // if game over, you can press 'C' to start again
    if (kushti.ko) {
        if (k == 'C') {
            g->init(g);
            keypad_flush();
        }
        return;
    }


    switch (k) {
    // Left Controls
    case '1': // back
        // TODO: see if the key is still held
        if (keypad_is_down('1')) {
            kushti.armaghan.state = ST_BLOCK;
        } else {
            kushti.armaghan.state = ST_BACKWARD;
            if (kushti.armaghan.x > 0) {
                kushti.armaghan.x--;
            }
        }
        break;
    case '4': // attack
        break;
    case '7': // forward
        // can't go through the opponent
        if (kushti.armaghan.x + L_WIDTH < kushti.ahmed.x - 1) {
            kushti.armaghan.x++;
        }
        break;
        kushti.armaghan.state = ST_STAND;

    // Right Controls
    case 'A': // back
        break;
    case 'B': // attack
        break;
    case 'C': // forward
        break;
    }
}

bool Game_Fighter_update(Game* g)
{
    return true;
}

void Game_Fighter_draw(const Game* g)
{
    matrix_clear();
    // draw left
    gfx_sprite_P(kushti.armaghan.x, MATRIX_HEIGHT - L_HEIGHT, L_SPRITE, L_WIDTH, L_HEIGHT);
}

Game game_kushti = {.name   = "KUSHTI",
                    .init   = Game_Fighter_init,
                    .input  = Game_Fighter_input,
                    .update = Game_Fighter_update,
                    .draw   = Game_Fighter_draw};
