/* host_android.c: Android. The activity (native/android/java) owns the screen and is called on the app's main thread;
 * the game runs on a thread of its own, started by the activity and ended with the process. What crosses between them
 * is an event queue, the window, the controllers' state and what is known of the screen, all under one lock.
 *
 * The window is there only while the app can be seen. The renderer takes it for as long as it has a surface on it and
 * is asked to let go, on the game's thread, before the system has it back; the main thread waits for that, but not
 * for ever.
 *
 * In the background host_poll_event does not return: the sound is closed, nothing is drawn and no time passes.
 *
 * For tests: am start -n com.strutb.ridgeracer/.GameActivity --es args "RR_STATS=1 --screenshot 900 a.png". Words that
 * begin with RR_ and have a = are the environment, the rest are the program's arguments; quotes hold a word together.
 * Relative names are in the app's folder on the shared storage, /sdcard/Android/data/com.strutb.ridgeracer/files,
 * and what the program prints is in the log under ridgeracer. */
#include <aaudio/AAudio.h>
#include <android/asset_manager_jni.h>
#include <android/keycodes.h>
#include <android/log.h>
#include <android/native_window_jni.h>
#include <errno.h>
#include <jni.h>
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "host/host.h"
#include "near_android.h"

#define TAG             "ridgeracer"
#define LET_GO_MS       2000            /* how long the system is kept waiting for the renderer */
#define STACK_SIZE      (16u << 20)     /* of the game's thread */
#define COUNT(a)        ((int)(sizeof(a) / sizeof((a)[0])))

static pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t s_news;           /* something below has changed; on the monotonic clock */

static JavaVM *s_vm;
static jclass s_java;                   /* GameActivity, and its static methods */
static struct { jmethodID text, tap, rumble, motor, message, multicast, ended; } s_call;
static AAssetManager *s_assets;
static char s_files[512], s_outside[512], s_locale[64], s_user[128], s_args[8192];

static void lock(void)   { pthread_mutex_lock(&s_lock); }
static void unlock(void) { pthread_mutex_unlock(&s_lock); }
static void news(void)   { pthread_cond_broadcast(&s_news); }

/* waits for news until the moment t of host_ticks_ns; 0 when it has passed */
static int wait_news(uint64_t t)
{
    struct timespec ts = { (time_t)(t / 1000000000u), (long)(t % 1000000000u) };
    return pthread_cond_timedwait(&s_news, &s_lock, &ts) != ETIMEDOUT;
}

static uint64_t in_ms(uint32_t ms) { return host_ticks_ns() + (uint64_t)ms * 1000000u; }

JNIEnv *host_android_env(void)
{
    JNIEnv *env = NULL;
    if (s_vm && (*s_vm)->GetEnv(s_vm, (void **)&env, JNI_VERSION_1_6) != JNI_OK)
        (*s_vm)->AttachCurrentThread(s_vm, &env, NULL);
    return env;
}

/* ---- events ---- */
enum { QUEUE = 1024 };
static host_event s_q[QUEUE];
static unsigned s_qh, s_qt;             /* taken, put */
static int s_resumed, s_win_focus, s_focus;     /* the activity's; what the game was told last */
static int s_closing;
static int s_opened;                    /* host_window_open was called: the game wants to be seen */

/* with the lock held */
static void push(host_event e)
{
    if (s_qt - s_qh == QUEUE)
        return;
    s_q[s_qt++ % QUEUE] = e;
    news();
}

static void push_key(int vk, int down)
{
    if (vk)
        push((host_event){ .type = HOST_EV_KEY, .vk = vk, .down = down });
}

static void push_char(int ch)
{
    push((host_event){ .type = HOST_EV_CHAR, .down = 1, .ch = ch });
}

static void pads_let_go(void);

static void focus_changed(void)
{
    int on = s_resumed && s_win_focus;
    if (on != s_focus) {
        s_focus = on;
        if (!on)
            pads_let_go();
        push((host_event){ .type = HOST_EV_FOCUS, .down = on });
    }
    news();
}

/* ---- the window ---- */
static ANativeWindow *s_win;            /* the one there is now */
static ANativeWindow *s_held;           /* the one the renderer has a surface on */
static ANativeWindow *s_told;           /* the renderer has been asked to let go of this one */
static int s_win_w, s_win_h;
static void (*s_let_go)(void);
static float s_safe[4], s_scale = 1, s_hz;

void host_window_on_lost(void (*let_go)(void)) { s_let_go = let_go; }

void *host_window_take(void)
{
    ANativeWindow *w;
    lock();
    w = s_win;
    if (w)
        ANativeWindow_acquire(w);
    s_held = w;
    unlock();
    return w;
}

void host_window_give(void)
{
    ANativeWindow *w;
    lock();
    w = s_held;
    s_held = s_told = NULL;
    news();
    unlock();
    if (w)
        ANativeWindow_release(w);
}

/* On the game's thread, with the lock held: has the renderer let go of a window that has gone. */
static void window_check(void)
{
    if (s_held && s_held != s_win && s_told != s_held && s_let_go) {
        s_told = s_held;
        unlock();
        s_let_go();
        lock();
    }
}

/* ---- sound ---- */
/* The stream runs at the device's own rate, since only then does Android give it the short way to the speaker; the
   game's 44100 is converted here, with a filter of 48 points: flat to 19.7 kHz, what is above the original's range
   80 dB down. */
enum { TAPS = 48, HOP = 192 };
static struct {
    AAudioStream *stream;
    host_audio_fn fn;
    void *user;
    int rate, off, away;                /* off: host_audio_enable(0); away: in the background */
    int xruns, burst;
    int up, down, phase;                /* the device's rate to the game's, in lowest terms; 0: the same */
    float *fir;                         /* up phases of TAPS */
    float in[2 * (TAPS + HOP)];
    int have, at;                       /* frames in in; the first one the next output needs */
} s_a;
static pthread_mutex_t s_a_lock = PTHREAD_MUTEX_INITIALIZER;    /* opening and closing */

static double bessel0(double x)
{
    double sum = 1, term = 1;
    for (int k = 1; k < 40; k++) {
        term *= (x / 2 / k) * (x / 2 / k);
        sum += term;
    }
    return sum;
}

static int filter_make(int from, int to)
{
    int a = from, b = to;
    while (b) {
        int r = a % b;
        a = b;
        b = r;
    }
    s_a.up = to / a;
    s_a.down = from / a;
    s_a.phase = 0;
    s_a.at = 0;
    s_a.have = TAPS / 2 - 1;            /* silence before the first frame */
    memset(s_a.in, 0, sizeof s_a.in);
    free(s_a.fir);
    s_a.fir = malloc((size_t)s_a.up * TAPS * sizeof *s_a.fir);
    if (!s_a.fir)
        return 0;
    for (int p = 0; p < s_a.up; p++) {
        double h[TAPS], sum = 0;
        for (int k = 0; k < TAPS; k++) {
            double t = k - (TAPS / 2 - 1) - (double)p / s_a.up, u = t / (TAPS / 2);
            h[k] = fabs(u) >= 1 ? 0 : (t == 0 ? 1 : sin(M_PI * t) / (M_PI * t)) * bessel0(8 * sqrt(1 - u * u));
            sum += h[k];
        }
        for (int k = 0; k < TAPS; k++)
            s_a.fir[p * TAPS + k] = (float)(h[k] / sum);
    }
    return 1;
}

static void convert(float *out, int frames)
{
    for (; frames > 0; frames--, out += 2) {
        const float *f, *x;
        float l = 0, r = 0;
        while (s_a.have - s_a.at < TAPS) {
            memmove(s_a.in, s_a.in + 2 * s_a.at, (size_t)(s_a.have - s_a.at) * 2 * sizeof(float));
            s_a.have -= s_a.at;
            s_a.at = 0;
            s_a.fn(s_a.in + 2 * s_a.have, HOP, s_a.user);
            s_a.have += HOP;
        }
        f = s_a.fir + s_a.phase * TAPS;
        x = s_a.in + 2 * s_a.at;
        for (int k = 0; k < TAPS; k++) {
            l += f[k] * x[2 * k];
            r += f[k] * x[2 * k + 1];
        }
        out[0] = l;
        out[1] = r;
        for (s_a.phase += s_a.down; s_a.phase >= s_a.up; s_a.phase -= s_a.up)
            s_a.at++;
    }
}

static aaudio_data_callback_result_t audio_fill(AAudioStream *s, void *user, void *data, int32_t frames)
{
    int x = AAudioStream_getXRunCount(s);
    (void)user;
    if (x > s_a.xruns) {                /* it ran dry: one burst more in hand */
        s_a.xruns = x;
        AAudioStream_setBufferSizeInFrames(s, AAudioStream_getBufferSizeInFrames(s) + s_a.burst);
    }
    if (s_a.up)
        convert(data, frames);
    else
        s_a.fn(data, frames, s_a.user);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

static void audio_stop(void)
{
    if (s_a.stream) {
        AAudioStream_requestStop(s_a.stream);
        AAudioStream_close(s_a.stream);         /* (waits for the callback) */
    }
    s_a.stream = NULL;
}

static void audio_error(AAudioStream *s, void *user, aaudio_result_t error);

static AAudioStream *stream_open(int rate)
{
    AAudioStreamBuilder *b;
    AAudioStream *s = NULL;
    if (AAudio_createStreamBuilder(&b) != AAUDIO_OK)
        return NULL;
    AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_FLOAT);
    AAudioStreamBuilder_setChannelCount(b, 2);
    if (rate)
        AAudioStreamBuilder_setSampleRate(b, rate);
    AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setSharingMode(b, AAUDIO_SHARING_MODE_EXCLUSIVE);
    AAudioStreamBuilder_setUsage(b, AAUDIO_USAGE_GAME);
    AAudioStreamBuilder_setContentType(b, AAUDIO_CONTENT_TYPE_MUSIC);
    AAudioStreamBuilder_setDataCallback(b, audio_fill, NULL);
    AAudioStreamBuilder_setErrorCallback(b, audio_error, NULL);
    if (AAudioStreamBuilder_openStream(b, &s) != AAUDIO_OK)
        s = NULL;
    AAudioStreamBuilder_delete(b);
    return s;
}

static int audio_start(void)
{
    AAudioStream *s = stream_open(0);
    int rate = s ? AAudioStream_getSampleRate(s) : 0, size;
    if (s && rate < s_a.rate) {                 /* a telephone's headset: Android converts better than this would */
        AAudioStream_close(s);
        s = stream_open(rate = s_a.rate);
    }
    if (!s)
        return 0;
    s_a.up = 0;
    if (rate != s_a.rate && !filter_make(s_a.rate, rate)) {
        AAudioStream_close(s);
        return 0;
    }
    s_a.xruns = 0;
    s_a.burst = AAudioStream_getFramesPerBurst(s);
    if (s_a.burst < 1)
        s_a.burst = 192;
    size = (rate / 125 + s_a.burst - 1) / s_a.burst;    /* 8 ms, and two bursts at least */
    AAudioStream_setBufferSizeInFrames(s, s_a.burst * (size < 2 ? 2 : size));
    s_a.stream = s;
    if (AAudioStream_requestStart(s) == AAUDIO_OK)
        return 1;
    audio_stop();
    return 0;
}

/* The device has gone (headphones pulled out): on with the one that is there now. */
static void *audio_again(void *gone)
{
    pthread_mutex_lock(&s_a_lock);
    if (s_a.stream == gone)
        audio_stop();
    for (int i = 0; i < 20 && s_a.fn && !s_a.away && !s_a.stream && !audio_start(); i++) {
        pthread_mutex_unlock(&s_a_lock);
        host_sleep_ms(100);
        pthread_mutex_lock(&s_a_lock);
    }
    pthread_mutex_unlock(&s_a_lock);
    return NULL;
}

static void audio_error(AAudioStream *s, void *user, aaudio_result_t error)
{
    pthread_t t;
    (void)user;
    (void)error;
    if (pthread_create(&t, NULL, audio_again, s) == 0)          /* a stream cannot be closed from here */
        pthread_detach(t);
}

static void audio_away(int away)
{
    pthread_mutex_lock(&s_a_lock);
    s_a.away = away;
    if (away)
        audio_stop();
    else if (s_a.fn && !s_a.stream)
        audio_start();
    pthread_mutex_unlock(&s_a_lock);
}

void host_audio_enable(int on) { s_a.off = !on; }

int host_audio_open(int rate, host_audio_fn fn, void *user)
{
    int ok;
    if (s_a.off)
        return 0;
    pthread_mutex_lock(&s_a_lock);
    s_a.rate = rate;
    s_a.fn = fn;
    s_a.user = user;
    ok = s_a.stream || audio_start();
    if (!ok)
        s_a.fn = NULL;
    pthread_mutex_unlock(&s_a_lock);
    return ok;
}

void host_audio_close(void)
{
    pthread_mutex_lock(&s_a_lock);
    audio_stop();
    s_a.fn = NULL;
    pthread_mutex_unlock(&s_a_lock);
}

/* ---- the game's side of the window and the events ---- */
/* In the background, with the lock held: waits there. 1 when it has. */
static int background(void)
{
    if (!s_opened || s_resumed || s_closing)
        return 0;
    unlock();
    audio_away(1);
    lock();
    while (!s_resumed && !s_closing) {
        window_check();
        if (!s_resumed && !s_closing && !(s_held && s_held != s_win && s_told != s_held))
            pthread_cond_wait(&s_news, &s_lock);
    }
    unlock();
    audio_away(0);
    lock();
    return 1;
}

int host_poll_event(host_event *ev, uint32_t wait_ms)
{
    uint64_t until = wait_ms ? in_ms(wait_ms == 0xFFFFFFFFu ? 1u << 30 : wait_ms) : 0;
    int got = 0;
    lock();
    for (;;) {
        window_check();
        if (s_qh != s_qt) {
            *ev = s_q[s_qh++ % QUEUE];
            got = 1;
            break;
        }
        if (background())
            continue;
        if (!until || !wait_news(until))
            until = 0;
        if (!until && s_qh == s_qt)
            break;
    }
    unlock();
    return got;
}

int host_window_open(int w, int h, int fullscreen, const char *title)
{
    int ok;
    (void)w;
    (void)h;
    (void)fullscreen;
    (void)title;
    lock();
    s_opened = 1;
    while (!s_win && !s_closing)
        pthread_cond_wait(&s_news, &s_lock);
    ok = s_win != NULL;
    unlock();
    return ok;
}

void host_window_close(void)
{
    lock();
    s_opened = 0;
    unlock();
}

int host_window_visible(void)
{
    int v;
    lock();
    v = s_win && s_resumed;
    unlock();
    return v;
}

void  host_window_fullscreen(int on) { (void)on; }
int   host_window_is_fullscreen(void) { return 1; }
void host_window_pointer(int show) { (void)show; }
void *host_window_handle(void)
{
    void *w;
    lock();
    w = s_win;
    unlock();
    return w;
}

void host_window_pixels(int *w, int *h)
{
    lock();
    *w = s_win ? s_win_w : 0;
    *h = s_win ? s_win_h : 0;
    unlock();
}

double host_display_hz(void)
{
    float hz;
    lock();
    hz = s_hz;
    unlock();
    return (double)hz;
}

void host_safe_area(float *left, float *top, float *right, float *bottom)
{
    lock();
    *left = s_safe[0];
    *top = s_safe[1];
    *right = s_safe[2];
    *bottom = s_safe[3];
    unlock();
}

float host_window_scale(void)
{
    float k;
    lock();
    k = s_scale;
    unlock();
    return k;
}

void host_text_input(int on)
{
    JNIEnv *env = host_android_env();
    if (env)
        (*env)->CallStaticVoidMethod(env, s_java, s_call.text, (jboolean)(on != 0));
}

void host_touch_feedback(void)
{
    JNIEnv *env = host_android_env();
    if (env)
        (*env)->CallStaticVoidMethod(env, s_java, s_call.tap);
}

/* device: a controller's, or -1 for the phone itself */
static void rumble(int device, float heavy, float light)
{
    JNIEnv *env = host_android_env();
    if (env)
        (*env)->CallStaticVoidMethod(env, s_java, s_call.rumble, (jint)device, (jfloat)heavy, (jfloat)light,
                                     (jint)HOST_RUMBLE_MS);
}

void host_phone_rumble(float heavy, float light) { rumble(-1, heavy, light); }

int host_phone_can_rumble(void)
{
    JNIEnv *env = host_android_env();
    return env && (*env)->CallStaticBooleanMethod(env, s_java, s_call.motor);
}

/* host_posix.c: a socket has joined a group, or the last such one is closed */
void host_android_multicast(int on)
{
    JNIEnv *env = host_android_env();
    if (env)
        (*env)->CallStaticVoidMethod(env, s_java, s_call.multicast, (jboolean)(on != 0));
}

static int s_message_up;

void host_message_box(const char *text, const char *caption)
{
    JNIEnv *env = host_android_env();
    jstring title, body;
    text = text ? text : "";
    caption = caption ? caption : "";
    fprintf(stderr, "%s: %s\n", caption, text);
    if (!env)
        return;
    title = (*env)->NewStringUTF(env, caption);
    body = (*env)->NewStringUTF(env, text);
    if (title && body) {
        lock();
        s_message_up = 1;
        unlock();
        (*env)->CallStaticVoidMethod(env, s_java, s_call.message, title, body);
        lock();
        while (s_message_up && !s_closing) {
            window_check();
            wait_news(in_ms(200));
        }
        unlock();
    }
    (*env)->ExceptionClear(env);
    (*env)->DeleteLocalRef(env, title);
    (*env)->DeleteLocalRef(env, body);
}

/* ---- keys ---- */
static int vk_of(int k)
{
    static const struct { short key, vk; } map[] = {
        { AKEYCODE_ESCAPE, 0x1B }, { AKEYCODE_ENTER, 0x0D }, { AKEYCODE_NUMPAD_ENTER, 0x0D }, { AKEYCODE_DEL, 0x08 },
        { AKEYCODE_SPACE, 0x20 }, { AKEYCODE_TAB, 0x09 }, { AKEYCODE_SHIFT_LEFT, 0x10 }, { AKEYCODE_SHIFT_RIGHT, 0x10 },
        { AKEYCODE_CTRL_LEFT, 0x11 }, { AKEYCODE_CTRL_RIGHT, 0x11 }, { AKEYCODE_ALT_LEFT, 0x12 },
        { AKEYCODE_ALT_RIGHT, 0x12 }, { AKEYCODE_DPAD_LEFT, 0x25 }, { AKEYCODE_DPAD_UP, 0x26 },
        { AKEYCODE_DPAD_RIGHT, 0x27 }, { AKEYCODE_DPAD_DOWN, 0x28 }, { AKEYCODE_PAGE_UP, 0x21 },
        { AKEYCODE_PAGE_DOWN, 0x22 }, { AKEYCODE_MOVE_END, 0x23 }, { AKEYCODE_MOVE_HOME, 0x24 },
        { AKEYCODE_INSERT, 0x2D }, { AKEYCODE_FORWARD_DEL, 0x2E }, { AKEYCODE_SEMICOLON, 0xBA },
        { AKEYCODE_EQUALS, 0xBB }, { AKEYCODE_COMMA, 0xBC }, { AKEYCODE_MINUS, 0xBD }, { AKEYCODE_PERIOD, 0xBE },
        { AKEYCODE_SLASH, 0xBF }, { AKEYCODE_GRAVE, 0xC0 }, { AKEYCODE_LEFT_BRACKET, 0xDB },
        { AKEYCODE_BACKSLASH, 0xDC }, { AKEYCODE_RIGHT_BRACKET, 0xDD }, { AKEYCODE_APOSTROPHE, 0xDE },
        { AKEYCODE_NUMPAD_MULTIPLY, 0x6A }, { AKEYCODE_NUMPAD_ADD, 0x6B }, { AKEYCODE_NUMPAD_SUBTRACT, 0x6D },
        { AKEYCODE_NUMPAD_DOT, 0x6E }, { AKEYCODE_NUMPAD_DIVIDE, 0x6F },
    };
    if (k >= AKEYCODE_A && k <= AKEYCODE_Z)
        return 'A' + (k - AKEYCODE_A);
    if (k >= AKEYCODE_0 && k <= AKEYCODE_9)
        return '0' + (k - AKEYCODE_0);
    if (k >= AKEYCODE_F1 && k <= AKEYCODE_F12)
        return 0x70 + (k - AKEYCODE_F1);
    if (k >= AKEYCODE_NUMPAD_0 && k <= AKEYCODE_NUMPAD_9)
        return 0x60 + (k - AKEYCODE_NUMPAD_0);
    for (int i = 0; i < COUNT(map); i++)
        if (map[i].key == k)
            return map[i].vk;
    return 0;
}

/* ---- controllers ---- */
enum { PADS = 8, NINTENDO = 0x057E, SONY = 0x054C };
static struct {
    int on, device, vendor;
    unsigned keys;                      /* the buttons that come as keys */
    float x, y, rx, ry, lt, rt, hx, hy;
    char name[96];
} s_pad[PADS];
static int s_pad_last;                  /* the one used last */

/* with the lock held */
static int pad_slot(int device)
{
    for (int i = 0; i < PADS; i++)
        if (s_pad[i].on && s_pad[i].device == device)
            return i;
    return -1;
}

static void pads_let_go(void)
{
    for (int i = 0; i < PADS; i++) {
        s_pad[i].keys = 0;
        s_pad[i].x = s_pad[i].y = s_pad[i].rx = s_pad[i].ry = 0;
        s_pad[i].lt = s_pad[i].rt = s_pad[i].hx = s_pad[i].hy = 0;
    }
}

static unsigned pad_button(int vendor, int key, int scan)
{
    if (vendor == NINTENDO)             /* by place, whatever name Android has for them: the kernel's codes */
        switch (scan) {
        case 0x130: return HOST_PAD_A;          /* BTN_SOUTH, printed B */
        case 0x131: return HOST_PAD_B;          /* BTN_EAST, printed A */
        case 0x132:                             /* (without the kernel's driver for it) */
        case 0x134: return HOST_PAD_X;          /* BTN_WEST, printed Y */
        case 0x133: return HOST_PAD_Y;          /* BTN_NORTH, printed X */
        }
    switch (key) {
    case AKEYCODE_BUTTON_A:         return HOST_PAD_A;
    case AKEYCODE_BUTTON_B:         return HOST_PAD_B;
    case AKEYCODE_BUTTON_X:         return HOST_PAD_X;
    case AKEYCODE_BUTTON_Y:         return HOST_PAD_Y;
    case AKEYCODE_BUTTON_L1:        return HOST_PAD_LB;
    case AKEYCODE_BUTTON_R1:        return HOST_PAD_RB;
    case AKEYCODE_BUTTON_L2:        return HOST_PAD_LT;
    case AKEYCODE_BUTTON_R2:        return HOST_PAD_RT;
    case AKEYCODE_BUTTON_THUMBL:    return HOST_PAD_L3;
    case AKEYCODE_BUTTON_THUMBR:    return HOST_PAD_R3;
    case AKEYCODE_BUTTON_START:
    case AKEYCODE_MENU:             return HOST_PAD_MENU;
    case AKEYCODE_BUTTON_SELECT:
    case AKEYCODE_BACK:             return HOST_PAD_VIEW;
    case AKEYCODE_DPAD_UP:          return HOST_PAD_UP;
    case AKEYCODE_DPAD_DOWN:        return HOST_PAD_DOWN;
    case AKEYCODE_DPAD_LEFT:        return HOST_PAD_LEFT;
    case AKEYCODE_DPAD_RIGHT:       return HOST_PAD_RIGHT;
    }
    return 0;
}

static void pad_state(int i, host_pad *p)
{
    memset(p, 0, sizeof *p);
    p->lx = s_pad[i].x;
    p->ly = s_pad[i].y;
    p->rx = s_pad[i].rx;
    p->ry = s_pad[i].ry;
    p->lt = s_pad[i].lt;
    p->rt = s_pad[i].rt;
    p->buttons = s_pad[i].keys & ~(unsigned)(HOST_PAD_LT | HOST_PAD_RT);
    if (p->lt < 0.01f && s_pad[i].keys & HOST_PAD_LT)   /* one whose triggers are only buttons */
        p->lt = 1;
    if (p->rt < 0.01f && s_pad[i].keys & HOST_PAD_RT)
        p->rt = 1;
    p->buttons |= (p->lt > 0.33f ? HOST_PAD_LT : 0u) | (p->rt > 0.33f ? HOST_PAD_RT : 0u) |
                  (s_pad[i].hx < -0.5f ? HOST_PAD_LEFT : 0u) | (s_pad[i].hx > 0.5f ? HOST_PAD_RIGHT : 0u) |
                  (s_pad[i].hy < -0.5f ? HOST_PAD_UP : 0u) | (s_pad[i].hy > 0.5f ? HOST_PAD_DOWN : 0u);
}

static void pad_used(int i)
{
    host_pad p;
    pad_state(i, &p);
    if (host_pad_in_use(&p))
        s_pad_last = i;
}

/* the one used last, else the first there is; -1: none */
static int pad_now(void)
{
    if (s_pad[s_pad_last].on)
        return s_pad_last;
    for (int i = 0; i < PADS; i++)
        if (s_pad[i].on)
            return i;
    return -1;
}

int host_pad_read(host_pad *p)
{
    int i;
    memset(p, 0, sizeof *p);
    lock();
    i = pad_now();
    if (i >= 0)
        pad_state(i, p);
    unlock();
    return i >= 0;
}

int host_pad_kind(char *name, int n)
{
    int i, kind = HOST_PADS_NONE;
    if (n > 0)
        name[0] = 0;
    lock();
    i = pad_now();
    if (i >= 0) {
        if (n > 0)
            snprintf(name, (size_t)n, "%s", s_pad[i].name);
        kind = s_pad[i].vendor == SONY ? HOST_PADS_PLAYSTATION :
               s_pad[i].vendor == NINTENDO ? HOST_PADS_NINTENDO : HOST_PADS_XBOX;
    }
    unlock();
    return kind;
}

void host_pad_rumble(float heavy, float light)
{
    static int shaking = -1;            /* the one whose motors run */
    int i, device;
    lock();
    i = pad_now();
    device = i >= 0 ? s_pad[i].device : -1;
    unlock();
    if (shaking >= 0 && shaking != device)      /* another has taken over */
        rumble(shaking, 0, 0);
    if (device >= 0 && (heavy > 0 || light > 0 || shaking == device))
        rumble(device, heavy, light);
    shaking = heavy > 0 || light > 0 ? device : -1;
}

/* ---- the process, its folders, its data ---- */
void host_set_app_name(const char *dir, const char *title)
{
    (void)dir;                          /* the app has folders of its own */
    (void)title;
}

void host_init(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    host_mkdir(host_save_dir());
}

void host_shutdown(void) { host_audio_close(); }

const char *host_save_dir(void)
{
    const char *e = getenv("RR_SAVEDIR");
    return e && *e ? e : s_files;
}

const char *host_resource_dir(void)
{
    const char *e = getenv("RR_RESDIR");
    return e && *e ? e : s_files;
}

const char *host_locale(void) { return s_locale; }
const char *host_user_name(void) { return s_user; }

int host_data_open(int64_t *offset, int64_t *size)
{
    AAsset *a = s_assets ? AAssetManager_open(s_assets, "rrdata.bin", AASSET_MODE_RANDOM) : NULL;
    off64_t at = 0, n = 0;
    int fd = a ? AAsset_openFileDescriptor64(a, &at, &n) : -1;
    if (a)
        AAsset_close(a);
    *offset = at;
    *size = n;
    return fd;
}

/* What is printed goes to the log, a line at a time. */
static int s_log_pipe[2] = { -1, -1 };

static void *log_run(void *arg)
{
    char b[1024];
    size_t n = 0;
    ssize_t k;
    (void)arg;
    while ((k = read(s_log_pipe[0], b + n, sizeof b - 1 - n)) > 0) {
        char *p = b, *e;
        n += (size_t)k;
        b[n] = 0;
        while ((e = strchr(p, '\n')) != NULL) {
            *e = 0;
            __android_log_write(ANDROID_LOG_INFO, TAG, p);
            p = e + 1;
        }
        n = (size_t)(b + n - p);
        memmove(b, p, n + 1);
        if (n == sizeof b - 1) {
            __android_log_write(ANDROID_LOG_INFO, TAG, b);
            n = 0;
        }
    }
    return NULL;
}

/* exit from deep inside the game: not through the ends of the system's own threads, which run on */
static void leave_now(void)
{
    fflush(NULL);
    _exit(0);
}

/* The words of s_args, in place: ' and " hold one together, \ takes the next as it is. */
static int words(char *s, char **out, int most)
{
    int n = 0;
    char *w = s;
    while (n < most) {
        char quote = 0;
        while (*s == ' ' || *s == '\t' || *s == '\n')
            s++;
        if (!*s)
            break;
        out[n++] = w;
        for (; *s && (quote || (*s != ' ' && *s != '\t' && *s != '\n')); s++) {
            if (quote ? *s == quote : *s == '\'' || *s == '"')
                quote = quote ? 0 : *s;
            else if (*s == '\\' && s[1])
                *w++ = *++s;
            else
                *w++ = *s;
        }
        if (*s)
            s++;
        *w++ = 0;
    }
    return n;
}

static void *game_run(void *arg)
{
    static char *word[256], *argv[258] = { "ridgeracer" };
    int n = words(s_args, word, COUNT(word)), argc = 1, status;
    JNIEnv *env;
    (void)arg;
    pthread_setname_np(pthread_self(), "game");
    if (chdir(s_outside) != 0)
        fprintf(stderr, "ridgeracer: %s: %s\n", s_outside, strerror(errno));
    for (int i = 0; i < n; i++) {
        char *eq = strchr(word[i], '=');
        if (eq && !strncmp(word[i], "RR_", 3)) {
            *eq = 0;
            setenv(word[i], eq + 1, 1);
        } else {
            argv[argc++] = word[i];
        }
    }
    status = os_main(argc, argv);
    printf("ridgeracer: ended, status %d\n", status);

    if ((env = host_android_env()) != NULL)
        (*env)->CallStaticVoidMethod(env, s_java, s_call.ended);
    lock();                             /* the screen goes first, or the system would start the app again */
    for (uint64_t until = in_ms(1500); !s_closing && wait_news(until);)
        ;
    unlock();
    fflush(NULL);
    host_sleep_ms(50);                  /* for the log */
    _exit(status);
    return NULL;
}

/* ---- the activity's side ---- */
#define JAVA(type, name) JNIEXPORT type JNICALL Java_com_strutb_ridgeracer_GameActivity_##name

jint JNI_OnLoad(JavaVM *vm, void *reserved)
{
    pthread_condattr_t a;
    JNIEnv *env;
    (void)reserved;
    s_vm = vm;
    pthread_condattr_init(&a);
    pthread_condattr_setclock(&a, CLOCK_MONOTONIC);
    pthread_cond_init(&s_news, &a);
    pthread_condattr_destroy(&a);
    if ((env = host_android_env()) != NULL)
        near_android_init(env);
    return JNI_VERSION_1_6;
}

static void text_of(JNIEnv *env, jstring s, char *out, size_t n)
{
    const char *c = s ? (*env)->GetStringUTFChars(env, s, NULL) : NULL;
    snprintf(out, n, "%s", c ? c : "");
    if (c)
        (*env)->ReleaseStringUTFChars(env, s, c);
}

JAVA(void, nativeStart)(JNIEnv *env, jclass cls, jobject assets, jstring args, jstring files, jstring outside,
                        jstring locale, jstring user)
{
    static int started;
    pthread_attr_t a;
    pthread_t t;
    if (started)                        /* a new screen for the game that is running */
        return;
    started = 1;
    s_java = (*env)->NewGlobalRef(env, cls);
    s_call.text = (*env)->GetStaticMethodID(env, cls, "textInput", "(Z)V");
    s_call.tap = (*env)->GetStaticMethodID(env, cls, "tap", "()V");
    s_call.rumble = (*env)->GetStaticMethodID(env, cls, "rumble", "(IFFI)V");
    s_call.motor = (*env)->GetStaticMethodID(env, cls, "hasMotor", "()Z");
    s_call.message = (*env)->GetStaticMethodID(env, cls, "message", "(Ljava/lang/String;Ljava/lang/String;)V");
    s_call.multicast = (*env)->GetStaticMethodID(env, cls, "multicast", "(Z)V");
    s_call.ended = (*env)->GetStaticMethodID(env, cls, "ended", "()V");
    s_assets = AAssetManager_fromJava(env, (*env)->NewGlobalRef(env, assets));
    text_of(env, args, s_args, sizeof s_args);
    text_of(env, files, s_files, sizeof s_files);
    text_of(env, outside, s_outside, sizeof s_outside);
    text_of(env, locale, s_locale, sizeof s_locale);
    text_of(env, user, s_user, sizeof s_user);

    if (pipe(s_log_pipe) == 0) {
        dup2(s_log_pipe[1], 1);
        dup2(s_log_pipe[1], 2);
        close(s_log_pipe[1]);
        setvbuf(stdout, NULL, _IOLBF, 0);
        if (pthread_create(&t, NULL, log_run, NULL) == 0)
            pthread_detach(t);
    }
    atexit(leave_now);
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, STACK_SIZE);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&t, &a, game_run, NULL) != 0)
        abort();
    pthread_attr_destroy(&a);
}

JAVA(void, nativeSurface)(JNIEnv *env, jclass cls, jobject surface, jint w, jint h)
{
    ANativeWindow *win = surface ? ANativeWindow_fromSurface(env, surface) : NULL, *old;
    (void)cls;
    lock();
    old = s_win;
    s_win = win;
    s_win_w = win ? w : 0;
    s_win_h = win ? h : 0;
    news();
    if (old && old != win)              /* the system wants it back when this returns */
        for (uint64_t until = in_ms(LET_GO_MS); s_held == old && wait_news(until);)
            ;
    unlock();
    if (old)
        ANativeWindow_release(old);     /* (each fromSurface has taken one) */
}

JAVA(void, nativeResumed)(JNIEnv *env, jclass cls, jboolean on)
{
    (void)env;
    (void)cls;
    lock();
    s_resumed = on;
    focus_changed();
    unlock();
}

JAVA(void, nativeFocus)(JNIEnv *env, jclass cls, jboolean on)
{
    (void)env;
    (void)cls;
    lock();
    s_win_focus = on;
    focus_changed();
    unlock();
}

JAVA(void, nativeClose)(JNIEnv *env, jclass cls)
{
    (void)env;
    (void)cls;
    lock();
    s_closing = 1;
    push((host_event){ .type = HOST_EV_CLOSE });
    news();
    unlock();
}

JAVA(void, nativeLayout)(JNIEnv *env, jclass cls, jfloat left, jfloat top, jfloat right, jfloat bottom, jfloat scale,
                         jfloat hz)
{
    (void)env;
    (void)cls;
    lock();
    s_safe[0] = left;
    s_safe[1] = top;
    s_safe[2] = right;
    s_safe[3] = bottom;
    s_scale = scale > 0 ? scale : 1;
    s_hz = hz;
    unlock();
}

JAVA(void, nativeTouch)(JNIEnv *env, jclass cls, jint id, jint phase, jfloat x, jfloat y)
{
    (void)env;
    (void)cls;
    lock();
    if (phase == HOST_TOUCH_MOVE)       /* only the latest place of a finger that nobody has asked for yet */
        for (unsigned i = s_qt; i != s_qh; i--) {
            host_event *e = &s_q[(i - 1) % QUEUE];
            if (e->type != HOST_EV_TOUCH || (e->id == id && e->phase != HOST_TOUCH_MOVE))
                break;
            if (e->id == id) {
                e->x = x;
                e->y = y;
                unlock();
                return;
            }
        }
    push((host_event){ .type = HOST_EV_TOUCH, .id = id, .phase = phase, .x = x, .y = y });
    unlock();
}

JAVA(jboolean, nativeKey)(JNIEnv *env, jclass cls, jint device, jint key, jint scan, jboolean down, jint ch)
{
    int i, vk = vk_of(key), used = 1;
    (void)env;
    (void)cls;
    lock();
    i = pad_slot(device);
    if (i >= 0) {
        unsigned bit = pad_button(s_pad[i].vendor, key, scan);
        s_pad[i].keys = down ? s_pad[i].keys | bit : s_pad[i].keys & ~bit;
        pad_used(i);
        used = bit != 0 || (key >= AKEYCODE_BUTTON_A && key <= AKEYCODE_BUTTON_MODE);
    } else {
        push_key(vk, down);
        if (down && (vk == 0x0D || vk == 0x08 || vk == 0x1B))   /* characters too, as on the other systems */
            push_char(vk);
        else if (down && ch >= 0x20 && ch != 0x7F)
            push_char(ch);
        used = vk != 0 || ch >= 0x20;
    }
    unlock();
    return (jboolean)used;
}

JAVA(void, nativeChar)(JNIEnv *env, jclass cls, jint ch)
{
    (void)env;
    (void)cls;
    lock();
    push_char(ch);
    unlock();
}

JAVA(void, nativePad)(JNIEnv *env, jclass cls, jint device, jint vendor, jstring name)
{
    int i;
    (void)cls;
    lock();
    i = pad_slot(device);
    if (!name) {
        if (i >= 0)
            memset(&s_pad[i], 0, sizeof s_pad[i]);
    } else {
        for (int k = 0; k < PADS && i < 0; k++)
            if (!s_pad[k].on)
                i = k;
        if (i >= 0) {
            memset(&s_pad[i], 0, sizeof s_pad[i]);
            s_pad[i].on = 1;
            s_pad[i].device = device;
            s_pad[i].vendor = vendor;
            text_of(env, name, s_pad[i].name, sizeof s_pad[i].name);
        }
    }
    unlock();
}

JAVA(void, nativeAxes)(JNIEnv *env, jclass cls, jint device, jfloat x, jfloat y, jfloat rx, jfloat ry, jfloat lt,
                       jfloat rt, jfloat hx, jfloat hy)
{
    int i;
    (void)env;
    (void)cls;
    lock();
    i = pad_slot(device);
    if (i >= 0) {
        s_pad[i].x = x;
        s_pad[i].y = y;
        s_pad[i].rx = rx;
        s_pad[i].ry = ry;
        s_pad[i].lt = lt;
        s_pad[i].rt = rt;
        s_pad[i].hx = hx;
        s_pad[i].hy = hy;
        pad_used(i);
    }
    unlock();
}

JAVA(void, nativeMessageRead)(JNIEnv *env, jclass cls)
{
    (void)env;
    (void)cls;
    lock();
    s_message_up = 0;
    news();
    unlock();
}
