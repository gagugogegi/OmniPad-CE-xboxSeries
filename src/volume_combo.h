#ifndef VOLUME_COMBO_H
#define VOLUME_COMBO_H

#include <stdint.h>
#include "pad_types.h"

/* View (Create) + D-pad up/down changes the jack volume. View alone reaches the console only when
 * released, as a short tap, so the combo never opens the Create menu. */
#define VC_STEP_PCT     2
#define VC_DELAY_MS   400    /* held this long before it repeats */
#define VC_REPEAT_MS  100
#define VC_TAP_MS      80

typedef struct {
    int      held, used;
    uint32_t dir;            /* D-pad direction stepping the volume */
    uint32_t swallow;        /* D-pad bits hidden from the game until released */
    long     repeat_at, tap_until;
} volume_combo_t;

/* Returns the buttons the console should see; *step gets the volume change, in percent. */
static inline uint32_t volume_combo_filter(volume_combo_t *v, uint32_t b, long now, int *step)
{
    const uint32_t ud = PAD_DPAD_UP | PAD_DPAD_DOWN;
    *step = 0;
    v->swallow &= b;
    if (b & PAD_BTN_CREATE) {
        if (!v->held) { v->held = 1; v->used = 0; v->dir = 0; v->tap_until = 0; v->swallow = b & ud; }
        uint32_t fresh = b & ud & ~v->swallow;
        if (fresh) {
            v->dir = (fresh & PAD_DPAD_UP) ? PAD_DPAD_UP : PAD_DPAD_DOWN;
            v->swallow |= fresh;
            v->used = 1;
            v->repeat_at = now + VC_DELAY_MS;
            *step = v->dir == PAD_DPAD_UP ? VC_STEP_PCT : -VC_STEP_PCT;
        } else if (v->dir && (b & v->dir) && now >= v->repeat_at) {
            v->repeat_at = now + VC_REPEAT_MS;
            *step = v->dir == PAD_DPAD_UP ? VC_STEP_PCT : -VC_STEP_PCT;
        }
        if (v->dir && !(b & v->dir)) v->dir = 0;
        return b & ~(PAD_BTN_CREATE | ud);
    }
    if (v->held) {
        v->held = 0;
        v->dir = 0;
        if (!v->used) v->tap_until = now + VC_TAP_MS;
    }
    b &= ~v->swallow;
    if (v->tap_until && now < v->tap_until) b |= PAD_BTN_CREATE;
    return b;
}

#endif
