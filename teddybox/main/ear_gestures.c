#include "ear_gestures.h"

eg_action_t ear_gesture_step(ear_gesture_t *g, int64_t now_us, bool ear_big, bool ear_small, bool upside_down)
{
    if (ear_big && ear_small)
    {
        if (!g->both_since)
        {
            g->both_since = now_us ? now_us : 1;
            g->level = 0;
            return EG_NONE;
        }
        int64_t held = now_us - g->both_since;
        if (g->level < 0)
        {
            return EG_NONE;
        }
        if ((g->level > 0 && !upside_down) || held >= EG_CANCEL_US)
        {
            g->level = -1;
            return EG_CANCELLED;
        }
        if (upside_down && g->level < 2 && held >= EG_OFW_US)
        {
            g->level = 2;
            return EG_OFW_ARMED;
        }
        if (upside_down && g->level < 1 && held >= EG_RESTART_US)
        {
            g->level = 1;
            return EG_RESTART_ARMED;
        }
        return EG_NONE;
    }

    if (!g->both_since)
    {
        return EG_NONE;
    }
    /* let go (one ear is enough) */
    int64_t held = now_us - g->both_since;
    int level = g->level;
    g->both_since = 0;
    g->level = 0;
    if (level == 2)
    {
        return EG_OFW;
    }
    if (level == 1)
    {
        return EG_RESTART;
    }
    if (level == 0 && held < EG_POWEROFF_MAX_US)
    {
        return EG_POWEROFF;
    }
    return EG_NONE;
}

eh_action_t ear_hold_step(ear_hold_t *h, int64_t now_us, bool ear_big, bool ear_small)
{
    bool big_press = ear_big && !h->big_prev;
    bool small_press = ear_small && !h->small_prev;
    h->big_prev = ear_big;
    h->small_prev = ear_small;

    if (ear_big && ear_small)
    {
        /* both ears: their own gestures, a single-ear hold ends here */
        h->ear = 0;
        return EH_NONE;
    }

    eh_action_t a = EH_NONE;
    if (h->ear)
    {
        bool big = h->ear == EH_EAR_BIG;
        int64_t t = now_us - h->since;
        if (big ? ear_big : ear_small)
        {
            if (h->stage == 0 && t >= EH_SKIP_US && t < EH_SKIP_MAX_US)
            {
                h->stage = 1;
                return EH_ARMED;
            }
            if (!big && h->stage < 2 && t >= EH_SLEEP_US)
            {
                h->stage = 2;
                return EH_SLEEP;
            }
            return EH_NONE;
        }
        /* let go; not armed yet: it was held under 1 s when last read */
        if (t < EH_SKIP_MAX_US)
        {
            if (h->stage == 0)
            {
                a = big ? EH_TAP_BIG : EH_TAP_SMALL;
            }
            else if (h->stage == 1)
            {
                a = big ? EH_NEXT : EH_PREV;
            }
        }
        h->ear = 0;
    }

    /* a new hold starts with the press of one ear while the other is up */
    if (big_press)
    {
        h->ear = EH_EAR_BIG;
    }
    else if (small_press)
    {
        h->ear = EH_EAR_SMALL;
    }
    if (h->ear)
    {
        h->since = now_us;
        h->stage = 0;
    }
    return a;
}
