/* rumble.c: the motors of the controller, or of the phone while fingers play. The race says each tick how hard they run
 * (os_rumble, from src/race/PadRumble.c); in a tick without a word they stand still, so that no menu, replay or pause has
 * to stop them.
 *
 * What changes a little goes out every few ticks only: a wireless controller takes no more, and a phone's motor would never
 * get up to speed. RR_RUMBLE_LOG=1 writes down what would be felt, also without a window. */
#include <math.h>
#include <stdlib.h>

#include "host/host.h"
#include "os/os_int.h"

enum {
    STEPS = 16,                         /* strengths told apart */
    CHANGE_TICKS = 4,                   /* between two changes, but for a hit and the end */
    AGAIN_TICKS = 20,                   /* the same again, before HOST_RUMBLE_MS is over */
    SAMPLE_TICKS = 20
};
enum { ON_NOTHING, ON_PAD, ON_PHONE };

static float s_heavy, s_light;          /* said for this tick */
static int   s_sample;                  /* ticks left of os_rumble_sample */
static int   s_on, s_sent[2], s_age;    /* what runs, how hard, in STEPS, and since when */

void os_rumble(float heavy, float light)
{
    s_heavy = fmaxf(s_heavy, fminf(heavy, 1));
    s_light = fmaxf(s_light, fminf(light, 1));
}

void os_rumble_sample(void) { s_sample = SAMPLE_TICKS; }

int os_rumble_can(void)
{
#if HOST_MOBILE
    if (host_phone_can_rumble())
        return 1;
#endif
    return os_input_has_pad();
}

/* what plays, and so shakes */
static int in_hand(void)
{
    int device = os_input_device();
    if (device == 1)
        return ON_PAD;
#if HOST_MOBILE
    if (device == 2 && host_phone_can_rumble())
        return ON_PHONE;
#endif
    return ON_NOTHING;
}

static void send(int on, int heavy, int light)
{
    float a = (float)heavy / STEPS, b = (float)light / STEPS;
    static int log = -1;
    if (log < 0)
        log = getenv("RR_RUMBLE_LOG") != NULL;
    if (log)
        fprintf(stderr, "rumble %u: %s %.2f %.2f\n", os_frame_count(), on == ON_PAD ? "controller" : on ? "phone" : "-",
                (double)a, (double)b);
    if (!os_args.headless && !os_args.fast) {
        if (on == ON_PAD)
            host_pad_rumble(a, b);
#if HOST_MOBILE
        if (on == ON_PHONE)
            host_phone_rumble(a, b);
#endif
    }
    s_on = heavy || light ? on : ON_NOTHING;
    s_sent[0] = heavy;
    s_sent[1] = light;
    s_age = 0;
}

void os_rumble_stop(void)
{
    s_heavy = s_light = 0;
    s_sample = 0;
    if (s_on)
        send(s_on, 0, 0);
}

void os_rumble_frame(void)
{
    int on = in_hand(), heavy, light;

    if (s_sample > 0) {
        s_sample--;
        os_rumble(0.6f, 0.6f);
    }
    if (!os_view_vibration() || !os_focused())
        s_heavy = s_light = 0;
    heavy = on ? (int)ceilf(s_heavy * STEPS) : 0;
    light = on ? (int)ceilf(s_light * STEPS) : 0;
    s_heavy = s_light = 0;
    s_age++;
    if (s_on && (s_on != on || (!heavy && !light)))
        send(s_on, 0, 0);
    if (!heavy && !light)
        return;
    if (!s_on || heavy > s_sent[0] + 2 || light > s_sent[1] + 2 || s_age >= AGAIN_TICKS ||
        (s_age >= CHANGE_TICKS && (heavy != s_sent[0] || light != s_sent[1])))
        send(on, heavy, light);
}
