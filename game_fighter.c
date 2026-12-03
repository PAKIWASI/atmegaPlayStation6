/*
    2D Fighting Game.
    The Left-side fighter is Armaghan and right side fighter is Ahmed.
    Hitbox is a Rect of WIDTH x HEIGHT
    Left Side controls: ABC  (A = back, B = attack, C = forward)
    Right Side controls: 147   (1 = back, 4 = attack, 7 = forward)
*/

#include "collision.h"
#include "common.h"
#include "game.h"
#include "gfx.h"
#include "keypad.h"
#include "matrix.h"

#include <avr/pgmspace.h>
#include <string.h>


// update() runs about 30 times per second. All tick counts in STATS assume this
#define TICK_MS 33

// Back button held for <= this many ticks counts as a tap (step back)
// longer is a block with no movement. 6 ticks is about 200 ms
#define TAP_TICKS 6

/*
normal:                 block:                  attack:
    010                     010                     010
    111     010             11111     010           1111111     010
    010     111             010 1   11111           010      111111
    010     010             010 1   1 010           010         010
    101     101             101     1 101           101         101
    101     101             101       101           101         101

Block and attack are drawn on top of the normal sprite in draw().
The attack arm is drawn from attack_rect(), so what you see is exactly what hits.
*/

// gfx_sprite_P wants bit 7 = leftmost pixel, so a 3-wide row sits in the TOP 3 bits (unlike the font)
static const u8 L_SPRITE[6] PROGMEM = {0b01000000, 0b11100000, 0b01000000, 0b01000000, 0b10100000, 0b10100000};

static const u8 R_SPRITE[5] PROGMEM = {0b01000000, 0b11100000, 0b01000000, 0b10100000, 0b10100000};


typedef enum {
    // Idle on the ground. Also covers walking forward: holding the forward
    // button just moves the fighter while staying in this state, because
    // walking never locks out any other action. Can start an attack, start
    // a block, and can be hit (which sends the fighter to ST_HITSTUN).
    ST_STAND,

    // Short step away from the opponent, entered when the back button is
    // tapped and released quickly (held <= TAP_TICKS). The fighter moves
    // `backstep` pixels, then is stuck here for `backstep_lag` ticks with no
    // input accepted. Can be hit during the lag, which is the cost of
    // retreating. Returns to ST_STAND when the timer runs out.
    ST_BACKWARD,

    // Back button is held. Starts the instant back is pressed, so blocking
    // is never delayed. A hit here does only chip damage (`chip`) and a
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

    // Just got hit while not blocking. Takes the attacker's `dmg`, is knocked
    // back by the attacker's `knockback`, and loses all input for the
    // attacker's `hitstun` ticks. This is what makes landing a hit worth it,
    // since the attacker gets time to act before the victim can. Returns to
    // ST_STAND when the timer ends.
    ST_HITSTUN,

    // Health reached 0. Ignores all input and can't be hit. The game moves
    // on to the round-over or winner screen from here.
    ST_KO,
} STATE;


// Everything that differs between the two fighters
typedef struct {
    // Body width in pixels. Also the width of the hurtbox (the area that can be hit).
    u8 width;

    // Body height in pixels. The body always stands on the bottom row, so its
    // top is at MATRIX_HEIGHT - height.
    u8 height;

    // Starting health points. Each point of damage removes one.
    u8 health;

    // Which sprite row (0 = top) the arm is on. The attack hitbox is one pixel
    // tall at this row, so a swing hits at the height the arm is drawn.
    u8 arm_row;

    // How many pixels past the front of the body the attack reaches.
    u8 reach;

    // Damage this fighter's hit does to an opponent who is not blocking.
    u8 dmg;

    // Damage this fighter's hit does to an opponent who IS blocking.
    u8 chip;

    // Pixels the opponent is pushed back when hit. A blocking opponent is
    // pushed half this far (rounded down).
    u8 knockback;

    // Attack ticks before the hitbox appears (arm pulled back). The opponent
    // can see this coming. Shorter = faster attack.
    u8 startup;

    // Attack ticks the hitbox is out. A swing can hit at most once.
    u8 active;

    // Attack ticks after the hitbox is gone where this fighter can't act.
    // Longer = a missed swing is easier to punish.
    u8 recovery;

    // Ticks the opponent can't act after being hit by this fighter's attack.
    // Must be > (active - 1) + recovery. The margin over that is the hit advantage.
    u8 hitstun;

    // Ticks per pixel while walking forward. Lower = faster. The first pixel
    // happens right away, then one every `walk_every` ticks while held.
    u8 walk_every;

    // Pixels moved by a quick tap of the back button.
    u8 backstep;

    // Ticks this fighter is stuck (and can be hit) after a back tap.
    u8 backstep_lag;

    // Left edge of the body at the start of a round, in matrix columns.
    // The two start values are mirror images of each other.
    i8 start_x;

    // Which way the fighter faces: +1 = right, -1 = left. "Forward" is toward
    // the opponent, so it moves by +dir, "back" moves by -dir.
    i8 dir;

    // Sprite rows, one byte per row, stored in flash (PROGMEM). Width <= 8.
    const u8* sprite;

    // Keypad characters for this fighter's three buttons.
    char key_bck;
    char key_atk;
    char key_fwd;
} Stats;

static const Stats STATS[2] = {
    // Armaghan: left side fighter, heavy
    [0] =
        {
            // 3 wide
            .width = 3,
            // 6 tall: one pixel taller than the light fighter
            .height = 6,
            // 12 hits from Ahmed's 1 damage
            .health = 12,
            // arm is the second row of the sprite
            .arm_row = 1,
            // long arm
            .reach = 4,
            // 2x damage for the big guy
            .dmg = 2,
            // chips a blocking opponent for 1
            .chip = 1,
            // big shove
            .knockback = 2,
            // slow wind-up (8 ticks, about 0.25 s)
            .startup = 8,
            // hitbox out for 3 ticks
            .active = 3,
            // long recovery (12 ticks): a missed swing is punishable
            .recovery = 12,
            // 2 + 12 = 14 ticks left after the hit, so 17 = +2 on hit
            .hitstun = 17,
            // one pixel every 4 ticks
            .walk_every = 4,
            // back tap moves 1 pixel
            .backstep = 1,
            // and leaves him stuck for 8 ticks
            .backstep_lag = 8,
            // mirror of the right fighter's 18
            .start_x = 11,
            // faces right
            .dir     = 1,
            .sprite  = L_SPRITE,
            .key_bck = 'A', // back
            .key_atk = 'B', // attack
            .key_fwd = 'C', // forward
        },

    // Ahmed: right side fighter, light
    [1] =
        {
            // 3 wide
            .width = 3,
            // 5 tall
            .height = 5,
            // 10 hit points
            .health = 10,
            // arm is the second row of the sprite (0b111)
            .arm_row = 1,
            // shorter arm than the heavy
            .reach = 3,
            // 1 damage per hit
            .dmg = 1,
            // no chip damage through a block
            .chip = 0,
            // small shove
            .knockback = 1,
            // fast wind-up (3 ticks, about 0.1 s)
            .startup = 3,
            // hitbox out for 2 ticks
            .active = 2,
            // short recovery (5 ticks)
            .recovery = 5,
            // 1 + 5 = 6 ticks left after the hit, so 8 = +2 on hit
            .hitstun = 8,
            // one pixel every 2 ticks: twice as fast as the heavy
            .walk_every = 2,
            // back tap moves 2 pixels
            .backstep = 2,
            // and leaves him stuck for 5 ticks
            .backstep_lag = 5,
            // mirror of the left fighter's 11 (32 - 11 - 3)
            .start_x = 18,
            // faces left
            .dir     = -1,
            .sprite  = R_SPRITE,
            .key_bck = '1', // back
            .key_atk = '4', // attack
            .key_fwd = '7', // forward
        },
};

typedef struct {
    const Stats* s;
    STATE        state;
    i8           x;           // left edge of the body, in matrix columns
    i8           hp;          // HP, going from the max hp down to 0
    u8           timer;       // ticks left in BACKWARD / HITSTUN (no input accepted)
    u8           phase_tick;  // ticks elapsed in the current ATTACK (startup/active/recovery)
    u8           back_held;   // ticks the back button has been held in BLOCK
    u8           walk_cnt;    // counts ticks while walking, to pace `walk_every` (goes from 0 to walk_every ticks)
    bool         hit_landed;  // set when the current swing has hit, so it can't hit twice
    bool         atk_pressed; // set by input(), consumed and cleared by update() each tick
} Fighter;

typedef struct {
    Fighter f[2]; // f[0] = Armaghan (left, heavy), f[1] = Ahmed (right, light)
    bool    ko;   // game over
} Kushti;

static Kushti kushti;



// The area of the screen the fighter's body covers (what can be hit)
static inline Rect body_rect(const Fighter* f)
{
    return (Rect){f->x, MATRIX_HEIGHT - f->s->height, f->s->width, f->s->height};
}

// The area a swing hits: one pixel tall at the arm row, `reach` wide,
// starting at the front edge of the body.
static Rect attack_rect(const Fighter* f)
{
    Rect b = body_rect(f);
    i8   x = f->s->dir > 0 ? b.x + b.w : b.x - f->s->reach;
    return (Rect){x, b.y + f->s->arm_row, f->s->reach, 1};
}

// Move dx pixels (sign = direction), one pixel at a time,
// stopping at walls and at the other fighter.
static void try_move(Fighter* me, const Fighter* foe, i8 dx)
{
    i8   step = dx > 0 ? 1 : -1;
    i8   n    = dx > 0 ? dx : -dx;
    Rect r    = body_rect(me);
    Rect o    = body_rect(foe);

    for (; n > 0; n--) {
        r.x += step; // simulate the step
        if (r.x < 0 || r.x + r.w > MATRIX_WIDTH) {
            return; // wall is in the way
        }
        if (aabb_overlap(r, o)) {
            return; // opponent is in the way
        }
        me->x = r.x; // actually take the step
    }
}

// Knockback: pushed away from the attacker, clamped to the screen
static void shove(Fighter* f, i8 px, i8 dir)
{
    i8 nx = f->x + dir * px;
    i8 mx = MATRIX_WIDTH - f->s->width;
    f->x  = nx < 0 ? 0 : (nx > mx ? mx : nx);
}

// is the attack hitbox of `f` out this tick? (active phase of a swing)
static inline bool hitbox_active(const Fighter* f)
{
    return f->state == ST_ATTACK && f->phase_tick >= f->s->startup && f->phase_tick < f->s->startup + f->s->active;
}

// see if the attack of `a` hit 'd'
static inline bool attack_hits(const Fighter* a, const Fighter* d)
{
    if (!hitbox_active(a) || a->hit_landed || d->state == ST_KO) {
        return false;
    }
    return aabb_overlap(attack_rect(a), body_rect(d));
}

// apply the attack of `a` to `d`
static void apply_hit(Fighter* a, Fighter* d)
{
    const Stats* as = a->s;

    a->hit_landed = true;

    // opp was blocking: chip damage and knockback
    if (d->state == ST_BLOCK) {
        d->hp -= as->chip;
        shove(d, as->knockback / 2, as->dir);
    } else { // opp was not blocking, full damage, knockback and hitstun
        d->hp -= as->dmg;
        shove(d, as->knockback, as->dir);
        d->state      = ST_HITSTUN;
        d->timer      = as->hitstun;
        d->phase_tick = 0; // cancels any swing in progress
        d->back_held  = 0;
        d->walk_cnt   = 0;
    }

    if (d->hp <= 0) {
        d->hp    = 0;
        d->state = ST_KO;
    }
}

// One tick of one fighter: polls held keys, advances timers and state.
static void fighter_step(Fighter* me, const Fighter* foe)
{
    const Stats* s   = me->s;
    bool         bck = keypad_is_down(s->key_bck);
    bool         fwd = keypad_is_down(s->key_fwd);

    switch (me->state) {
    case ST_STAND:
        if (bck) {
            me->state     = ST_BLOCK;
            me->back_held = 1;
            me->walk_cnt  = 0; // reset walk tick
        } else if (me->atk_pressed) {
            me->state      = ST_ATTACK;
            me->phase_tick = 0; // start swing
            me->hit_landed = false;
            me->walk_cnt   = 0; // reset walk tick
        } else if (fwd) {
            // moves on the first tick, then every walk_every ticks while held
            if (me->walk_cnt == 0) {
                try_move(me, foe, s->dir);
            }
            if (++me->walk_cnt >= s->walk_every) { // reached walk_every ticks
                me->walk_cnt = 0;
            }
        } else {
            me->walk_cnt = 0; // no forward press, reset walk tick
        }
        break;

    case ST_BLOCK:
        if (bck) {
            if (me->back_held < 255) { // block timer
                me->back_held++;
            }
        } else {
            // we held back for less than TAP_TICKS, it's a backstep
            if (me->back_held <= TAP_TICKS) {
                try_move(me, foe, -1 * s->dir * s->backstep); // -1 as we go in opposite dir of forward
                me->state = ST_BACKWARD;
                me->timer = s->backstep_lag; // backstep penalty
            } else {
                me->state = ST_STAND; // reached block limit, go to stand
            }
            me->back_held = 0;
        }
        break;

    case ST_BACKWARD:
    case ST_HITSTUN:
        if (me->timer > 0) { // can't attack for `timer` ticks
            me->timer--;
        }
        if (me->timer == 0) { // paid the penalty, go back to stand
            me->state = ST_STAND;
        }
        break;

    case ST_ATTACK:
        me->phase_tick++; // advance the attack
        if (me->phase_tick >= s->startup + s->active + s->recovery) {
            me->state = ST_STAND; // we did the whole attack: startup,active and recovery
        }
        break;

    case ST_KO:
        break;
    }
}

// one pixel, skipped if off-screen (block guard and arm can poke past the walls)
static void px(i8 x, i8 y)
{
    if (x >= 0 && x < MATRIX_WIDTH) {
        gfx_hline(x, y, 1, true);
    }
}


void Game_Fighter_init(Game* g)
{
    memset(&kushti, 0, sizeof(Kushti));

    for (u8 i = 0; i < 2; i++) {
        Fighter* f = &kushti.f[i];
        f->s       = &STATS[i];
        f->x       = STATS[i].start_x;
        f->hp      = STATS[i].health;
        f->state   = ST_STAND;
    }

    g->tick_ms = TICK_MS;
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

    // input just looks for the attack button

    for (u8 i = 0; i < 2; i++) {
        if (k == kushti.f[i].s->key_atk) {
            kushti.f[i].atk_pressed = true;
        }
    }
}

bool Game_Fighter_update(Game* g)
{
    (void)g;

    if (kushti.ko) {
        return true;
    }

    Fighter* l = &kushti.f[0];
    Fighter* r = &kushti.f[1];

    // advance state
    fighter_step(l, r);
    fighter_step(r, l);

    // Work out both hits before applying either, so neither side wins ties.
    // If both swings connect on the same tick, both fighters get hit (a trade)
    bool l_hits = attack_hits(l, r);
    bool r_hits = attack_hits(r, l);
    if (l_hits) {
        apply_hit(l, r);
    }
    if (r_hits) {
        apply_hit(r, l);
    }

    l->atk_pressed = false;
    r->atk_pressed = false;

    kushti.ko = (l->state == ST_KO) || (r->state == ST_KO);
    return true;
}

void Game_Fighter_draw(const Game* g)
{
    (void)g;
    matrix_clear();

    if (kushti.ko) {
        // the fighter who is KO lost. a trade can KO both on the same tick
        bool        l_ko = kushti.f[0].state == ST_KO;
        bool        r_ko = kushti.f[1].state == ST_KO;
        const char* text = (l_ko && r_ko) ? "DRAW" : (l_ko ? "WINNER R" : "WINNER L");
        gfx_text((MATRIX_WIDTH - gfx_text_width(text)) / 2, 1, text);
        return;
    }

    // health bars
    gfx_hline(0, 0, kushti.f[0].hp, true);
    gfx_hline(MATRIX_WIDTH - kushti.f[1].hp, 0, kushti.f[1].hp, true);

    for (u8 i = 0; i < 2; i++) {
        const Fighter* f   = &kushti.f[i];
        const Stats*   s   = f->s;
        Rect           b   = body_rect(f);
        i8             arm = b.y + s->arm_row;
        i8             fx  = s->dir > 0 ? b.x + b.w : b.x - 1; // first column in front of the body

        // blink while in hitstun
        if (f->state == ST_HITSTUN && (f->timer & 2)) {
            continue;
        }

        // body
        gfx_sprite_P(b.x, b.y, s->sprite, s->width, s->height);

        if (hitbox_active(f)) {
            // arm out: exactly the hitbox
            Rect a = attack_rect(f);
            for (i8 x = a.x; x < a.x + a.w; x++) {
                px(x, a.y);
            }
        } else if (f->state == ST_ATTACK && f->phase_tick < s->startup) {
            // wind-up: arm pulled back one pixel behind the body
            px(s->dir > 0 ? b.x - 1 : b.x + b.w, arm);
        } else if (f->state == ST_BLOCK) {
            // guard: arm out one pixel, then a 3 tall shield one pixel further
            px(fx, arm);
            for (i8 y = arm; y < arm + 3; y++) {
                px(fx + s->dir, y);
            }
        }
    }
}

Game game_kushti = {.name   = "KUSHTI",
                    .init   = Game_Fighter_init,
                    .input  = Game_Fighter_input,
                    .update = Game_Fighter_update,
                    .draw   = Game_Fighter_draw};
