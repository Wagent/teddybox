#pragma once
/*
 * Gestures with both ears, aligned with the original firmware and the
 * Hackiebox CFW so that parents with several boxes use the same gestures:
 *   - both ears pressed and let go within 2 s: power off (Hackiebox CFW)
 *   - box upside down, both ears held 10 s, let go: restart (as original)
 *   - box upside down, both ears held 20 s, let go: original firmware
 * The long gestures act only when the ears are let go, so the firmware
 * that starts next never sees the ears still held upside down (in the
 * original that is restart, on the charger factory reset). Held 30 s:
 * nothing. Turning the box upright while holding cancels.
 * Plain C without ESP-IDF, unit tested on a PC.
 */
#include <stdbool.h>
#include <stdint.h>

#define EG_POWEROFF_MAX_US (2 * 1000000LL)
#define EG_RESTART_US (10 * 1000000LL)
#define EG_OFW_US (20 * 1000000LL)
#define EG_CANCEL_US (30 * 1000000LL)

typedef enum
{
    EG_NONE,
    EG_RESTART_ARMED, /* 10 s reached: signal, restart when let go */
    EG_OFW_ARMED,     /* 20 s reached: signal, original firmware when let go */
    EG_CANCELLED,     /* held too long or turned upright: nothing when let go */
    EG_POWEROFF,
    EG_RESTART,
    EG_OFW,
} eg_action_t;

typedef struct
{
    int64_t both_since; /* 0 = not both pressed */
    int level;          /* 0 nothing, 1 restart armed, 2 original armed, -1 cancelled */
} ear_gesture_t;

/* call regularly; upside_down: box upside down (true without a working
   accelerometer, so that the way back to the original firmware stays) */
eg_action_t ear_gesture_step(ear_gesture_t *g, int64_t now_us, bool ear_big, bool ear_small, bool upside_down);

/*
 * One ear held alone, only used with ears_skip = 1 (off by default; without
 * it main.c handles the ears exactly as before):
 *   - let go before 1 s: EH_TAP_BIG / EH_TAP_SMALL, the caller makes the
 *     volume step (and its beep) only now, so a hold never changes the volume
 *   - held 1 s: EH_ARMED, short beep; let go now (before 2 s): EH_NEXT (big
 *     ear) or EH_PREV (small ear)
 *   - small ear held 3 s: EH_SLEEP while still held, sleep timer on/off
 *   - let go later: nothing
 * Pressing the other ear as well ends it (both ears: ear_gesture_step), and
 * a hold only starts with a press of one ear while the other one is up, so
 * the ear left over after a both-ears gesture never skips.
 */
#define EH_SKIP_US (1 * 1000000LL)
#define EH_SKIP_MAX_US (2 * 1000000LL)
#define EH_SLEEP_US (3 * 1000000LL)

typedef enum
{
    EH_NONE,
    EH_TAP_BIG,   /* big ear let go before 1 s: volume up */
    EH_TAP_SMALL, /* small ear let go before 1 s: volume down */
    EH_ARMED,     /* 1 s: beep; letting go now skips */
    EH_NEXT,      /* big ear let go between 1 and 2 s */
    EH_PREV,      /* small ear let go between 1 and 2 s */
    EH_SLEEP,     /* small ear still held at 3 s */
} eh_action_t;

#define EH_EAR_BIG 1
#define EH_EAR_SMALL 2

typedef struct
{
    int64_t since; /* press of the held ear */
    uint8_t ear;   /* 0 none, EH_EAR_BIG or EH_EAR_SMALL */
    uint8_t stage; /* 0 pressed, 1 armed (1 s), 2 sleep timer done */
    bool big_prev, small_prev;
} ear_hold_t;

/* call regularly (main loop, 100 ms) with the ear states */
eh_action_t ear_hold_step(ear_hold_t *h, int64_t now_us, bool ear_big, bool ear_small);
