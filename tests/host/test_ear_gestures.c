#include <stdio.h>
#include "ear_gestures.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
#define S 1000000LL

/* hold both ears from t0 to t1 in 100 ms steps; returns the last non-NONE action while held, *rel the action on letting go */
static eg_action_t hold(ear_gesture_t *g, int64_t t0, int64_t t1, bool upside, eg_action_t *rel)
{
    eg_action_t last = EG_NONE;
    for (int64_t t = t0; t <= t1; t += S / 10)
    {
        eg_action_t a = ear_gesture_step(g, t, true, true, upside);
        if (a != EG_NONE) last = a;
    }
    *rel = ear_gesture_step(g, t1 + S / 10, false, false, upside);
    return last;
}

/* one ear: press at t0, hold to t1 in 100 ms steps, let go; counts the actions */
typedef struct { int n[EH_SLEEP + 1]; int all; int64_t armed_at, sleep_at; } eh_count_t;
static eh_count_t one_ear(ear_hold_t *h, bool big, int64_t t0, int64_t t1)
{
    eh_count_t c = {0};
    for (int64_t t = t0; t <= t1 + S / 10; t += S / 10)
    {
        bool down = t <= t1;
        eh_action_t a = ear_hold_step(h, t, big && down, !big && down);
        c.n[a]++;
        c.all += a != EH_NONE;
        if (a == EH_ARMED) c.armed_at = t - t0;
        if (a == EH_SLEEP) c.sleep_at = t - t0;
    }
    return c;
}

int main(void)
{
    ear_gesture_t g = {0};
    eg_action_t rel, a;

    /* short press: power off, upright or upside down */
    a = hold(&g, 100 * S, 101 * S, false, &rel);
    CHECK(a == EG_NONE && rel == EG_POWEROFF);
    a = hold(&g, 200 * S, 201 * S, true, &rel);
    CHECK(rel == EG_POWEROFF);
    /* 3 s or upright 15 s: nothing */
    a = hold(&g, 300 * S, 303 * S, false, &rel);
    CHECK(a == EG_NONE && rel == EG_NONE);
    a = hold(&g, 400 * S, 415 * S, false, &rel);
    CHECK(a == EG_NONE && rel == EG_NONE);
    /* upside down 12 s: restart on letting go */
    a = hold(&g, 500 * S, 512 * S, true, &rel);
    CHECK(a == EG_RESTART_ARMED && rel == EG_RESTART);
    /* upside down 22 s: original firmware on letting go */
    a = hold(&g, 600 * S, 622 * S, true, &rel);
    CHECK(a == EG_OFW_ARMED && rel == EG_OFW);
    /* 31 s: cancelled */
    a = hold(&g, 700 * S, 731 * S, true, &rel);
    CHECK(a == EG_CANCELLED && rel == EG_NONE);
    /* armed, then turned upright while holding: cancelled */
    g = (ear_gesture_t){0};
    for (int64_t t = 800 * S; t <= 811 * S; t += S / 10) ear_gesture_step(&g, t, true, true, true);
    CHECK(g.level == 1);
    CHECK(ear_gesture_step(&g, 811 * S + 1, true, true, false) == EG_CANCELLED);
    CHECK(ear_gesture_step(&g, 812 * S, false, false, false) == EG_NONE);
    /* one ear only: nothing */
    CHECK(ear_gesture_step(&g, 900 * S, true, false, true) == EG_NONE && ear_gesture_step(&g, 901 * S, false, false, true) == EG_NONE);

    /* ---- one ear held (ears_skip = 1) ---- */
    ear_hold_t h = {0};
    eh_count_t c;
    /* short press: one volume step, on letting go */
    c = one_ear(&h, true, 1000 * S, 1000 * S + 3 * S / 10);
    CHECK(c.all == 1 && c.n[EH_TAP_BIG] == 1);
    c = one_ear(&h, false, 1010 * S, 1010 * S + 5 * S / 10);
    CHECK(c.all == 1 && c.n[EH_TAP_SMALL] == 1);
    /* 0.9 s: still a volume step; 1.0 s: armed, skips */
    c = one_ear(&h, true, 1013 * S, 1013 * S + 9 * S / 10);
    CHECK(c.all == 1 && c.n[EH_TAP_BIG] == 1);
    c = one_ear(&h, true, 1016 * S, 1017 * S);
    CHECK(c.all == 2 && c.n[EH_ARMED] == 1 && c.n[EH_NEXT] == 1);
    /* 1.5 s: armed at 1 s, next (big) or previous (small) chapter on letting go, no volume step */
    c = one_ear(&h, true, 1020 * S, 1020 * S + 15 * S / 10);
    CHECK(c.all == 2 && c.n[EH_ARMED] == 1 && c.armed_at == S && c.n[EH_NEXT] == 1);
    c = one_ear(&h, false, 1030 * S, 1030 * S + 15 * S / 10);
    CHECK(c.all == 2 && c.n[EH_ARMED] == 1 && c.n[EH_PREV] == 1);
    /* let go at 1.8 s (seen at 1.9 s) still skips, at 2.1 s not */
    c = one_ear(&h, true, 1040 * S, 1040 * S + 18 * S / 10);
    CHECK(c.n[EH_NEXT] == 1);
    c = one_ear(&h, true, 1050 * S, 1050 * S + 21 * S / 10);
    CHECK(c.all == 1 && c.n[EH_ARMED] == 1);
    c = one_ear(&h, false, 1060 * S, 1060 * S + 25 * S / 10);
    CHECK(c.all == 1 && c.n[EH_ARMED] == 1);
    /* big ear held long: only the beep; small ear: sleep timer once at 3 s, no skip */
    c = one_ear(&h, true, 1070 * S, 1080 * S);
    CHECK(c.all == 1 && c.n[EH_ARMED] == 1);
    c = one_ear(&h, false, 1100 * S, 1105 * S);
    CHECK(c.all == 2 && c.n[EH_ARMED] == 1 && c.n[EH_SLEEP] == 1 && c.sleep_at == 3 * S);
    /* both ears: nothing, and the ear still held afterwards does not start a hold */
    h = (ear_hold_t){0};
    CHECK(ear_hold_step(&h, 1300 * S, true, false) == EH_NONE);
    CHECK(ear_hold_step(&h, 1300 * S + S / 2, true, true) == EH_NONE);
    int any = 0;
    for (int64_t t = 1300 * S + 6 * S / 10; t <= 1305 * S; t += S / 10) any |= ear_hold_step(&h, t, true, false) != EH_NONE;
    any |= ear_hold_step(&h, 1305 * S + 1, false, false) != EH_NONE;
    CHECK(!any);
    /* armed, then the other ear too: cancelled, letting go does not skip */
    h = (ear_hold_t){0};
    for (int64_t t = 1400 * S; t <= 1400 * S + 12 * S / 10; t += S / 10) ear_hold_step(&h, t, false, true);
    CHECK(h.stage == 1);
    CHECK(ear_hold_step(&h, 1400 * S + 13 * S / 10, true, true) == EH_NONE);
    CHECK(ear_hold_step(&h, 1400 * S + 14 * S / 10, false, false) == EH_NONE);
    /* one ear let go and the other pressed in the same step: the skip counts, a new hold starts */
    h = (ear_hold_t){0};
    for (int64_t t = 1500 * S; t <= 1500 * S + 12 * S / 10; t += S / 10) ear_hold_step(&h, t, true, false);
    CHECK(ear_hold_step(&h, 1500 * S + 13 * S / 10, false, true) == EH_NEXT && h.ear == EH_EAR_SMALL);

    printf("ear_gestures: %s\n", fails ? "FAILED" : "all tests ok");
    return fails != 0;
}
