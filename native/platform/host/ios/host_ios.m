/* host_ios.m: the iPhone and iPad host: a screen for Metal, fingers, the phone's keyboard and a hardware one,
 * RemoteIO out (the game controllers are in host/apple).
 *
 * UIKit keeps the main thread; the game has one of its own, started when the view is first on the screen. What
 * UIKit says goes through one queue, which host_poll_event drains. In the background the game waits inside
 * host_poll_event: the system ends an app that uses the GPU there.
 */
#import <AVFoundation/AVFoundation.h>
#import <AudioToolbox/AudioToolbox.h>
#import <GameController/GameController.h>
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#import <UIKit/UIKit.h>
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <string.h>
#include <unistd.h>

#include "host/host.h"

static char s_save[1024], s_res[1024], s_locale[64];
static const char *s_app_dir = "Ridge Racer", *s_app_title = "Ridge Racer";
static int s_argc;
static char **s_argv;

/* ---- the event queue, and the game's standing still in the background ---- */
enum { QMAX = 512 };
static pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t s_cond = PTHREAD_COND_INITIALIZER;
static host_event s_q[QMAX];
static int s_qh, s_qt;
static int s_back, s_parked, s_over;    /* in the background; the game waits there; the game has ended */

static void push(const host_event *e)
{
    int n;
    pthread_mutex_lock(&s_lock);
    if (e->type == HOST_EV_TOUCH && e->phase == HOST_TOUCH_MOVE) {
        /* a finger moves more often than the game looks: its last place is enough */
        for (n = s_qt; n != s_qh;) {
            n = (n + QMAX - 1) % QMAX;
            if (s_q[n].type == HOST_EV_TOUCH && s_q[n].id == e->id) {
                if (s_q[n].phase != HOST_TOUCH_MOVE)
                    break;
                s_q[n] = *e;
                pthread_mutex_unlock(&s_lock);
                return;
            }
        }
    }
    n = (s_qt + 1) % QMAX;
    if (n != s_qh) {
        s_q[s_qt] = *e;
        s_qt = n;
        pthread_cond_broadcast(&s_cond);
    }
    pthread_mutex_unlock(&s_lock);
}

static void push_plain(int type, int vk, int down, int ch)
{
    host_event e = { .type = type, .vk = vk, .down = down, .ch = ch };
    push(&e);
}

static void push_text(NSString *t)
{
    NSUInteger i;
    for (i = 0; i < t.length; i++) {
        unichar ch = [t characterAtIndex:i];
        if (ch == '\n' || ch == '\r')
            push_plain(HOST_EV_CHAR, 0, 1, 13);
        else if (ch >= 0x20 && ch != 0x7F && (ch < 0xD800 || ch >= 0xE000) && (ch < 0xF700 || ch > 0xF8FF))
            push_plain(HOST_EV_CHAR, 0, 1, ch);
    }
}

static struct timespec after_ms(uint32_t ms)
{
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    t.tv_sec += ms / 1000;
    t.tv_nsec += (long)(ms % 1000) * 1000000L;
    if (t.tv_nsec >= 1000000000L) {
        t.tv_sec++;
        t.tv_nsec -= 1000000000L;
    }
    return t;
}

int host_poll_event(host_event *ev, uint32_t wait_ms)
{
    struct timespec until = after_ms(wait_ms == 0xFFFFFFFFu ? 0 : wait_ms);
    int got = 0;
    pthread_mutex_lock(&s_lock);
    for (;;) {
        if (s_qh != s_qt) {
            *ev = s_q[s_qh];
            s_qh = (s_qh + 1) % QMAX;
            got = 1;
            break;
        }
        if (s_back) {
            s_parked = 1;
            pthread_cond_broadcast(&s_cond);
            while (s_back)
                pthread_cond_wait(&s_cond, &s_lock);
            s_parked = 0;
            continue;
        }
        if (wait_ms == 0)
            break;
        if (wait_ms == 0xFFFFFFFFu)
            pthread_cond_wait(&s_cond, &s_lock);
        else if (pthread_cond_timedwait(&s_cond, &s_lock, &until) != 0)
            wait_ms = 0;
    }
    pthread_mutex_unlock(&s_lock);
    return got;
}

/* On the main thread. Into the background: not before the game stands still, so that it draws nothing more, unless
   it is held up in something long. */
static void go_back(int back)
{
    struct timespec until = after_ms(2000);
    pthread_mutex_lock(&s_lock);
    s_back = back;
    pthread_cond_broadcast(&s_cond);
    while (back && !s_parked && !s_over)
        if (pthread_cond_timedwait(&s_cond, &s_lock, &until) != 0)
            break;
    pthread_mutex_unlock(&s_lock);
}

/* ---- the screen, as the main thread last saw it ---- */
static CAMetalLayer *s_layer;
static struct { int w, h, shown; float scale, safe[4]; } s_view;    /* under s_lock */
static _Atomic int s_hz;

int host_window_open(int width, int height, int fullscreen, const char *title)
{
    (void)width; (void)height; (void)fullscreen; (void)title;
    return s_layer != nil;
}

void host_window_close(void) {}
void host_window_fullscreen(int on) { (void)on; }       /* the system gives the app its place */
int host_window_is_fullscreen(void) { return 1; }
void host_window_pointer(int show) { (void)show; }
double host_display_hz(void) { return (double)atomic_load(&s_hz); }
void *host_window_handle(void) { return (__bridge void *)s_layer; }

int host_window_visible(void)
{
    int v;
    pthread_mutex_lock(&s_lock);
    v = s_view.shown && !s_back;
    pthread_mutex_unlock(&s_lock);
    return v;
}

void host_window_pixels(int *w, int *h)
{
    pthread_mutex_lock(&s_lock);
    *w = s_view.w;
    *h = s_view.h;
    pthread_mutex_unlock(&s_lock);
}

void host_safe_area(float *left, float *top, float *right, float *bottom)
{
    pthread_mutex_lock(&s_lock);
    *left = s_view.safe[0];
    *top = s_view.safe[1];
    *right = s_view.safe[2];
    *bottom = s_view.safe[3];
    pthread_mutex_unlock(&s_lock);
}

float host_window_scale(void)
{
    float s;
    pthread_mutex_lock(&s_lock);
    s = s_view.scale;
    pthread_mutex_unlock(&s_lock);
    return s > 0 ? s : 1;
}

/* ---- keys: a keyboard's own numbers (USB HID) -> Win32 virtual key ---- */
static int vk_of(NSInteger hid)
{
    static const uint8_t k[] = {        /* from 0x28, Return */
        0x0D, 0x1B, 0x08, 0x09, 0x20, 0xBD, 0xBB, 0xDB, 0xDD, 0xDC, 0xDC, 0xBA, 0xDE, 0xC0, 0xBC, 0xBE, 0xBF, 0x14,
        0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B,     /* F1 .. F12 */
        0x2C, 0x91, 0x13, 0x2D, 0x24, 0x21, 0x2E, 0x23, 0x22, 0x27, 0x25, 0x28, 0x26,
        0x90, 0x6F, 0x6A, 0x6D, 0x6B, 0x0D, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x60, 0x6E,
    };
    static const uint8_t mod[8] = { 0x11, 0x10, 0x12, 0, 0x11, 0x10, 0x12, 0 };
    if (hid >= 0x04 && hid <= 0x1D)
        return 'A' + (int)(hid - 0x04);
    if (hid >= 0x1E && hid <= 0x26)
        return '1' + (int)(hid - 0x1E);
    if (hid == 0x27)
        return '0';
    if (hid >= 0x28 && hid < 0x28 + (NSInteger)sizeof k)
        return k[hid - 0x28];
    if (hid >= 0xE0 && hid <= 0xE7)
        return mod[hid - 0xE0];
    return 0;
}

/* ---- the view: a Metal layer over the whole window, the fingers on it, and what the phone's keyboard types ---- */
enum { FINGERS = 16 };
static BOOL s_typing;                   /* the game wants the keyboard; the main thread's own */

@interface RrView : UIView <UIKeyInput>
/* what the keyboard asks of whom it types for: plain letters, nothing put right or guessed */
@property (nonatomic) UITextAutocorrectionType autocorrectionType;
@property (nonatomic) UITextAutocapitalizationType autocapitalizationType;
@property (nonatomic) UITextSpellCheckingType spellCheckingType;
@property (nonatomic) UITextSmartQuotesType smartQuotesType;
@property (nonatomic) UITextSmartDashesType smartDashesType;
@property (nonatomic) UITextSmartInsertDeleteType smartInsertDeleteType;
@property (nonatomic) UITextInlinePredictionType inlinePredictionType API_AVAILABLE(ios(17.0));
@property (nonatomic) UIKeyboardType keyboardType;
@property (nonatomic) UIKeyboardAppearance keyboardAppearance;
@property (nonatomic) UIReturnKeyType returnKeyType;
- (void)measure;
- (void)fingersOff;
- (int)fingers;
@end

@implementation RrView {
    UITouch *_finger[FINGERS];          /* by their id */
    CGFloat _covered;                   /* how much of the foot is under the keyboard, in points */
}

+ (Class)layerClass { return [CAMetalLayer class]; }

- (instancetype)initWithFrame:(CGRect)frame
{
    if ((self = [super initWithFrame:frame])) {
        CAMetalLayer *l = (CAMetalLayer *)self.layer;
        NSNotificationCenter *nc = NSNotificationCenter.defaultCenter;
        self.multipleTouchEnabled = YES;
        self.backgroundColor = UIColor.blackColor;
        l.device = MTLCreateSystemDefaultDevice();
        l.pixelFormat = MTLPixelFormatBGRA8Unorm;
        l.framebufferOnly = YES;
        l.opaque = YES;
        s_layer = l;
        if (@available(iOS 18.0, *)) {  /* a controller's buttons are the game's, not the system's */
            GCEventInteraction *g = [GCEventInteraction new];
            g.handledEventTypes = GCUIEventTypeGamepad;
            [self addInteraction:g];
        }
        _autocorrectionType = UITextAutocorrectionTypeNo;
        _autocapitalizationType = UITextAutocapitalizationTypeNone;
        _spellCheckingType = UITextSpellCheckingTypeNo;
        _smartQuotesType = UITextSmartQuotesTypeNo;
        _smartDashesType = UITextSmartDashesTypeNo;
        _smartInsertDeleteType = UITextSmartInsertDeleteTypeNo;
        if (@available(iOS 17.0, *))
            _inlinePredictionType = UITextInlinePredictionTypeNo;
        _keyboardType = UIKeyboardTypeASCIICapable;
        _keyboardAppearance = UIKeyboardAppearanceDark;
        _returnKeyType = UIReturnKeyDone;
        self.inputAssistantItem.leadingBarButtonGroups = @[];   /* the iPad's bar above the keys */
        self.inputAssistantItem.trailingBarButtonGroups = @[];
        [nc addObserver:self selector:@selector(keyboardMoves:) name:UIKeyboardWillChangeFrameNotification object:nil];
        [nc addObserver:self selector:@selector(keyboardMoves:) name:UIKeyboardDidChangeFrameNotification object:nil];
        [nc addObserver:self selector:@selector(keyboardGoes:) name:UIKeyboardWillHideNotification object:nil];
    }
    return self;
}

/* One pixel of the picture is one of the display's. */
- (void)measure
{
    CGFloat sc = self.window.windowScene.screen.nativeScale;
    CGSize b = self.bounds.size, px;
    UIEdgeInsets in = self.safeAreaInsets;
    if (sc <= 0 || b.width < 1 || b.height < 1)
        return;
    px = CGSizeMake(floor(b.width * sc + 0.5), floor(b.height * sc + 0.5));
    if (s_layer.contentsScale != sc)
        s_layer.contentsScale = sc;
    if (!CGSizeEqualToSize(s_layer.drawableSize, px))
        s_layer.drawableSize = px;
    pthread_mutex_lock(&s_lock);
    s_view.w = (int)px.width;
    s_view.h = (int)px.height;
    s_view.scale = (float)sc;
    s_view.safe[0] = (float)(in.left * sc);
    s_view.safe[1] = (float)(in.top * sc);
    s_view.safe[2] = (float)(in.right * sc);
    s_view.safe[3] = (float)(fmin(fmax(in.bottom, _covered), b.height) * sc);
    pthread_mutex_unlock(&s_lock);
}

- (void)layoutSubviews { [super layoutSubviews]; [self measure]; }
- (void)safeAreaInsetsDidChange { [super safeAreaInsetsDidChange]; [self measure]; }
- (void)didMoveToWindow { [super didMoveToWindow]; [self measure]; }

/* ---- the phone's keyboard ---- */
/* It covers the foot when it stands there as wide as the screen; one that floats or is split covers nothing that
   counts. */
- (void)keyboardMoves:(NSNotification *)n
{
    UIScreen *screen = self.window.windowScene.screen;
    CGRect k = [n.userInfo[UIKeyboardFrameEndUserInfoKey] CGRectValue], all = screen.bounds;
    if (!screen)
        return;
    _covered = 0;
    if (s_typing && CGRectGetWidth(k) >= CGRectGetWidth(all) - 1 && CGRectGetMaxY(k) >= CGRectGetMaxY(all) - 1) {
        CGRect here = [self convertRect:k fromCoordinateSpace:screen.coordinateSpace];
        _covered = fmax(0, CGRectGetMaxY(self.bounds) - CGRectGetMinY(here));
    }
    [self measure];
}

- (void)keyboardGoes:(NSNotification *)n
{
    (void)n;
    _covered = 0;
    [self measure];
}

- (BOOL)canBecomeFirstResponder { return s_typing; }

/* Not asked for by the game: the player has put the keyboard away. */
- (BOOL)resignFirstResponder
{
    BOOL was = self.isFirstResponder, done = [super resignFirstResponder];
    if (was && done && s_typing) {
        s_typing = NO;
        push_plain(HOST_EV_CHAR, 0, 1, 27);
        dispatch_async(dispatch_get_main_queue(), ^{
            if (!s_typing)
                [self.nextResponder becomeFirstResponder];      /* the controller, for a hardware keyboard */
        });
    }
    return done;
}

- (BOOL)hasText { return YES; }         /* the game knows; delete always comes */
- (void)insertText:(NSString *)text { push_text(text); }
- (void)deleteBackward { push_plain(HOST_EV_CHAR, 0, 1, 8); }

/* ---- the fingers ---- */
- (void)tell:(UITouch *)t id:(int)i phase:(int)phase
{
    CGPoint p = [t locationInView:self];
    CGSize b = self.bounds.size;
    host_event e = { .type = HOST_EV_TOUCH, .id = i, .phase = phase };
    e.x = b.width > 0 ? (float)(p.x / b.width) : 0;
    e.y = b.height > 0 ? (float)(p.y / b.height) : 0;
    push(&e);
}

- (void)touches:(NSSet<UITouch *> *)touches phase:(int)phase
{
    for (UITouch *t in touches) {
        int i, hole = -1;
        for (i = 0; i < FINGERS && _finger[i] != t; i++)
            if (!_finger[i] && hole < 0)
                hole = i;
        if (i == FINGERS) {
            if (phase != HOST_TOUCH_DOWN || hole < 0)
                continue;
            i = hole;
            _finger[i] = t;
        }
        [self tell:t id:i phase:phase];
        if (phase == HOST_TOUCH_UP || phase == HOST_TOUCH_CANCEL)
            _finger[i] = nil;
    }
}

- (void)touchesBegan:(NSSet<UITouch *> *)t withEvent:(UIEvent *)e { (void)e; [self touches:t phase:HOST_TOUCH_DOWN]; }
- (void)touchesMoved:(NSSet<UITouch *> *)t withEvent:(UIEvent *)e { (void)e; [self touches:t phase:HOST_TOUCH_MOVE]; }
- (void)touchesEnded:(NSSet<UITouch *> *)t withEvent:(UIEvent *)e { (void)e; [self touches:t phase:HOST_TOUCH_UP]; }
- (void)touchesCancelled:(NSSet<UITouch *> *)t withEvent:(UIEvent *)e
{
    (void)e;
    [self touches:t phase:HOST_TOUCH_CANCEL];
}

- (void)fingersOff
{
    int i;
    for (i = 0; i < FINGERS; i++)
        if (_finger[i]) {
            [self tell:_finger[i] id:i phase:HOST_TOUCH_CANCEL];
            _finger[i] = nil;
        }
}

- (int)fingers
{
    int i, n = 0;
    for (i = 0; i < FINGERS; i++)
        n += _finger[i] != nil;
    return n;
}
@end

/* ---- the game's thread ---- */
static void *game(void *arg)
{
    int status;
    (void)arg;
    pthread_setname_np("game");
    @autoreleasepool {
        status = os_main(s_argc, s_argv);
    }
    fflush(NULL);
    pthread_mutex_lock(&s_lock);
    s_over = 1;
    pthread_cond_broadcast(&s_cond);
    pthread_mutex_unlock(&s_lock);
    _exit(status);                      /* (exit would take things down under UIKit's own threads) */
}

static void start_game(void)
{
    static int started;
    pthread_attr_t a;
    pthread_t t;
    if (started)
        return;
    started = 1;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, 16u << 20);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    pthread_attr_set_qos_class_np(&a, QOS_CLASS_USER_INTERACTIVE, 0);
    if (pthread_create(&t, &a, game, NULL) != 0)
        abort();
    pthread_attr_destroy(&a);
}

@interface RrController : UIViewController
- (void)letGo;
- (void)takeKeys;
- (void)display:(BOOL)on;
@end

@implementation RrController {
    CADisplayLink *_link;
    double _touched;                    /* when a finger was last on the screen */
    BOOL _byTouch;
    int _seen, _same;
}

- (void)loadView { self.view = [[RrView alloc] initWithFrame:CGRectMake(0, 0, 640, 360)]; }

- (void)viewDidAppear:(BOOL)animated
{
    [super viewDidAppear:animated];
    [(RrView *)self.view measure];
    pthread_mutex_lock(&s_lock);
    s_view.shown = 1;
    pthread_mutex_unlock(&s_lock);
    [self takeKeys];
    start_game();
}

- (void)viewWillTransitionToSize:(CGSize)size withTransitionCoordinator:(id<UIViewControllerTransitionCoordinator>)c
{
    [super viewWillTransitionToSize:size withTransitionCoordinator:c];
    [(RrView *)self.view fingersOff];
}

- (BOOL)canBecomeFirstResponder { return YES; }
- (BOOL)prefersStatusBarHidden { return YES; }
/* The bar at the foot goes away while no finger plays. While one does it stays, dimmed: only then does the system
   ask for a second swipe before it takes one from the edge for its own. */
- (BOOL)prefersHomeIndicatorAutoHidden { return !_byTouch; }
- (UIRectEdge)preferredScreenEdgesDeferringSystemGestures { return UIRectEdgeAll; }

- (UIInterfaceOrientationMask)supportedInterfaceOrientations
{
    return self.traitCollection.userInterfaceIdiom == UIUserInterfaceIdiomPad ? UIInterfaceOrientationMaskAll
                                                                              : UIInterfaceOrientationMaskAllButUpsideDown;
}

/* Asks the display for its highest rate: one that varies would else idle along at 60 Hz or less. The game keeps its
   own time; from this it only learns what the display does now (60 in low power mode, less when the phone is hot). */
- (void)display:(BOOL)on
{
    if (on && !_link) {
        float most = (float)self.view.window.windowScene.screen.maximumFramesPerSecond;
        if (most < 30)
            most = 60;
        _link = [CADisplayLink displayLinkWithTarget:self selector:@selector(refresh:)];
        _link.preferredFrameRateRange = CAFrameRateRangeMake(fminf(most, 80), most, most);
        [_link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
        _seen = _same = 0;
        atomic_store(&s_hz, (int)most);
    } else if (!on && _link) {
        [_link invalidate];
        _link = nil;
    }
}

- (void)refresh:(CADisplayLink *)link
{
    double most = (double)self.view.window.windowScene.screen.maximumFramesPerSecond;
    double dt = link.targetTimestamp - link.timestamp;
    BOOL by;
    if (most >= 30 && dt > 0) {
        int every = (int)lround(most * dt), hz = (int)lround(most / (every < 1 ? 1 : every));
        _same = hz == _seen ? _same + 1 : 0;
        _seen = hz;
        if (_same == 12)                /* not for one late refresh */
            atomic_store(&s_hz, hz);
    }
    if ([(RrView *)self.view fingers])
        _touched = link.timestamp;
    by = _touched > 0 && link.timestamp - _touched < 5;
    if (by != _byTouch) {
        _byTouch = by;
        [self setNeedsUpdateOfHomeIndicatorAutoHidden];
        [self setNeedsUpdateOfScreenEdgesDeferringSystemGestures];
    }
}

- (void)letGo { [(RrView *)self.view fingersOff]; }

/* Keys come to whoever is first in line: the view brings the phone's keyboard up with it, this does not. */
- (void)takeKeys
{
    if (s_typing)
        [self.view becomeFirstResponder];
    else
        [self becomeFirstResponder];
}

/* ---- a hardware keyboard ---- */
/* YES: the key is the game's alone. While the game wants text the system types with this keyboard too, through
   insertText, so the key goes on to it and its character is not sent from here. */
- (BOOL)key:(UIPress *)press down:(int)down
{
    UIKey *k = press.key;
    int vk;
    if (!k || (down && (k.modifierFlags & UIKeyModifierCommand)))
        return NO;
    if ((vk = vk_of(k.keyCode)) != 0)
        push_plain(HOST_EV_KEY, vk, down, 0);
    if (vk == 0x1B) {
        if (down)
            push_plain(HOST_EV_CHAR, 0, 1, 27);
        return YES;
    }
    if (s_typing)
        return NO;
    if (!down)
        return vk != 0;
    if (vk == 0x08 || vk == 0x0D)
        push_plain(HOST_EV_CHAR, 0, 1, vk);
    else if (![k.characters hasPrefix:@"UIKeyInput"])   /* (an arrow, a function key) */
        push_text(k.characters);
    return YES;
}

- (void)presses:(NSSet<UIPress *> *)presses down:(int)down event:(UIPressesEvent *)e step:(int)step
{
    NSMutableSet<UIPress *> *rest = [NSMutableSet set];
    for (UIPress *p in presses)
        if (![self key:p down:down])
            [rest addObject:p];
    if (!rest.count)
        return;
    if (step == 0)
        [super pressesBegan:rest withEvent:e];
    else if (step == 1)
        [super pressesEnded:rest withEvent:e];
    else
        [super pressesCancelled:rest withEvent:e];
}

- (void)pressesBegan:(NSSet<UIPress *> *)p withEvent:(UIPressesEvent *)e { [self presses:p down:1 event:e step:0]; }
- (void)pressesEnded:(NSSet<UIPress *> *)p withEvent:(UIPressesEvent *)e { [self presses:p down:0 event:e step:1]; }
- (void)pressesCancelled:(NSSet<UIPress *> *)p withEvent:(UIPressesEvent *)e { [self presses:p down:0 event:e step:2]; }
@end

/* ---- audio out: the output unit pulling the platform's mixer ---- */
/* Everything here but the mixing itself runs on s_sound, one thing after the other. */
static dispatch_queue_t s_sound;
static AudioComponentInstance s_unit;
static host_audio_fn s_afn;
static void *s_auser;
static int s_arate, s_audio_off;
static int s_wanted, s_running, s_broken, s_away;       /* opened; pulling; a call has the sound; in the background */

static OSStatus render(void *ref, AudioUnitRenderActionFlags *flags, const AudioTimeStamp *ts, UInt32 bus,
                       UInt32 frames, AudioBufferList *io)
{
    (void)ref; (void)flags; (void)ts; (void)bus;
    s_afn((float *)io->mBuffers[0].mData, (int)frames, s_auser);
    return noErr;
}

static void unit_drop(void)
{
    if (s_unit) {
        AudioOutputUnitStop(s_unit);
        AudioUnitUninitialize(s_unit);
        AudioComponentInstanceDispose(s_unit);
    }
    s_unit = NULL;
    s_running = 0;
}

static int unit_make(void)
{
    AudioComponentDescription desc = { kAudioUnitType_Output, kAudioUnitSubType_RemoteIO,
                                       kAudioUnitManufacturer_Apple, 0, 0 };
    AudioStreamBasicDescription fmt = {
        .mSampleRate = s_arate, .mFormatID = kAudioFormatLinearPCM,
        .mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked, .mFramesPerPacket = 1,
        .mChannelsPerFrame = 2, .mBitsPerChannel = 32, .mBytesPerFrame = 8, .mBytesPerPacket = 8 };
    AURenderCallbackStruct cb = { render, NULL };
    AVAudioSession *ses = [AVAudioSession sharedInstance];
    AudioComponent comp = AudioComponentFindNext(NULL, &desc);

    [ses setCategory:AVAudioSessionCategoryPlayback mode:AVAudioSessionModeDefault options:0 error:NULL];
    [ses setPreferredSampleRate:s_arate error:NULL];
    [ses setPreferredIOBufferDuration:0.008 error:NULL];
    if (!comp || AudioComponentInstanceNew(comp, &s_unit) != noErr) {
        s_unit = NULL;
        return 0;
    }
    if (AudioUnitSetProperty(s_unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &fmt,
                             sizeof fmt) != noErr ||
        AudioUnitSetProperty(s_unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb,
                             sizeof cb) != noErr ||
        AudioUnitInitialize(s_unit) != noErr) {
        unit_drop();
        return 0;
    }
    return 1;
}

/* The unit runs when the game has opened it and nothing keeps it from it. */
static void unit_follow(void)
{
    int run = s_wanted && !s_broken && !s_away;
    if (run && !s_unit && !unit_make())
        return;
    if (run && !s_running) {
        if ([[AVAudioSession sharedInstance] setActive:YES error:NULL])
            s_running = AudioOutputUnitStart(s_unit) == noErr;
    } else if (!run && s_running) {
        AudioOutputUnitStop(s_unit);
        s_running = 0;
    }
}

static void audio_away(int away)
{
    dispatch_async(s_sound, ^{
        s_away = away;
        if (!away)
            s_broken = 0;               /* the system does not always say when a call is over */
        unit_follow();
    });
}

static void watch_sound(void)
{
    NSNotificationCenter *nc = NSNotificationCenter.defaultCenter;
    [nc addObserverForName:AVAudioSessionInterruptionNotification object:nil queue:nil usingBlock:^(NSNotification *n) {
        int began = [n.userInfo[AVAudioSessionInterruptionTypeKey] unsignedIntegerValue] ==
                    AVAudioSessionInterruptionTypeBegan;
        dispatch_async(s_sound, ^{
            s_broken = began;
            unit_follow();
        });
    }];
    /* headphones, a speaker, a car: the unit goes on by itself, or was stopped by the change */
    [nc addObserverForName:AVAudioSessionRouteChangeNotification object:nil queue:nil usingBlock:^(NSNotification *n) {
        (void)n;
        dispatch_async(s_sound, ^{
            UInt32 on = 0, size = sizeof on;
            if (s_unit && s_running && AudioUnitGetProperty(s_unit, kAudioOutputUnitProperty_IsRunning,
                                                            kAudioUnitScope_Global, 0, &on, &size) == noErr && !on)
                s_running = 0;
            unit_follow();
        });
    }];
    [nc addObserverForName:AVAudioSessionMediaServicesWereResetNotification object:nil queue:nil
                usingBlock:^(NSNotification *n) {
        (void)n;
        dispatch_async(s_sound, ^{
            unit_drop();
            unit_follow();
        });
    }];
}

void host_audio_enable(int on) { s_audio_off = !on; }

int host_audio_open(int rate, host_audio_fn fn, void *user)
{
    __block int ok = 1;
    if (s_audio_off)
        return 0;
    dispatch_sync(s_sound, ^{
        if (s_wanted)
            return;
        s_afn = fn;
        s_auser = user;
        s_arate = rate;
        ok = unit_make();
        s_wanted = ok;
        unit_follow();
    });
    return ok;
}

void host_audio_close(void)
{
    dispatch_sync(s_sound, ^{
        s_wanted = 0;
        unit_drop();
    });
}

/* ---- the app ---- */
@interface RrScene : UIResponder <UIWindowSceneDelegate>
@property (strong, nonatomic) UIWindow *window;
@end

@implementation RrScene
- (RrController *)controller { return (RrController *)self.window.rootViewController; }

- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)o
{
    UIWindow *w;
    (void)session; (void)o;
    if (![scene isKindOfClass:[UIWindowScene class]])
        return;
    w = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    w.backgroundColor = UIColor.blackColor;
    w.rootViewController = [RrController new];
    [w makeKeyAndVisible];
    self.window = w;
}

- (void)sceneDidBecomeActive:(UIScene *)scene
{
    (void)scene;
    UIApplication.sharedApplication.idleTimerDisabled = YES;    /* a controller does not keep the screen on */
    [self.controller display:YES];
    [self.controller takeKeys];
    audio_away(0);
    push_plain(HOST_EV_FOCUS, 0, 1, 0);
}

- (void)sceneWillResignActive:(UIScene *)scene
{
    (void)scene;
    UIApplication.sharedApplication.idleTimerDisabled = NO;
    [self.controller letGo];
    push_plain(HOST_EV_FOCUS, 0, 0, 0);
}

- (void)sceneDidEnterBackground:(UIScene *)scene
{
    (void)scene;
    go_back(1);
    audio_away(1);
    [self.controller display:NO];
}

- (void)sceneWillEnterForeground:(UIScene *)scene
{
    (void)scene;
    [self.controller display:YES];
    go_back(0);
}
@end

@interface RrApp : UIResponder <UIApplicationDelegate>
@end

@implementation RrApp
- (UISceneConfiguration *)application:(UIApplication *)app
    configurationForConnectingSceneSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options
{
    UISceneConfiguration *c = [[UISceneConfiguration alloc] initWithName:nil sessionRole:session.role];
    (void)app; (void)options;
    c.delegateClass = [RrScene class];
    return c;
}
@end

/* The game's own arguments start at the first one with two dashes; what stands before is the system's. */
int main(int argc, char **argv)
{
    int i;
    for (i = 1; i < argc && strncmp(argv[i], "--", 2) != 0; i++)
        ;
    s_argv = calloc((size_t)argc + 1, sizeof *s_argv);
    if (!s_argv)
        return 1;
    s_argv[s_argc++] = argv[0];
    while (i < argc)
        s_argv[s_argc++] = argv[i++];
    @autoreleasepool {
        s_sound = dispatch_queue_create("com.strutb.ridgeracer.sound", DISPATCH_QUEUE_SERIAL);
        watch_sound();
        return UIApplicationMain(argc, argv, nil, NSStringFromClass([RrApp class]));
    }
}

/* ---- the rest of host.h ---- */
void host_set_app_name(const char *dir, const char *title)
{
    if (dir)
        s_app_dir = dir;
    if (title)
        s_app_title = title;
}

static NSString *folder(NSSearchPathDirectory d)
{
    return NSSearchPathForDirectoriesInDomains(d, NSUserDomainMask, YES).firstObject;
}

void host_init(int argc, char **argv)
{
    const char *e;
    (void)argc;
    (void)argv;
    @autoreleasepool {
        NSString *docs = folder(NSDocumentDirectory), *l = NSLocale.preferredLanguages.firstObject;
        /* a file named without a folder (--screenshot) is among the app's documents */
        if (docs && host_mkdir(docs.fileSystemRepresentation) && chdir(docs.fileSystemRepresentation) != 0)
            fprintf(stderr, "ridgeracer: no documents folder\n");
        e = getenv("RR_SAVEDIR");
        if (e && e[0])
            snprintf(s_save, sizeof s_save, "%s", e);
        else
            snprintf(s_save, sizeof s_save, "%s/%s", folder(NSApplicationSupportDirectory).fileSystemRepresentation,
                     s_app_dir);
        host_mkdir(s_save);
        e = getenv("RR_RESDIR");
        snprintf(s_res, sizeof s_res, "%s", e && e[0] ? e : NSBundle.mainBundle.resourcePath.fileSystemRepresentation);
        snprintf(s_locale, sizeof s_locale, "%s", l ? l.UTF8String : "en");
    }
}

void host_shutdown(void) { host_audio_close(); }
const char *host_save_dir(void) { return s_save; }
const char *host_resource_dir(void) { return s_res; }
const char *host_locale(void) { return s_locale; }

/* on the main thread */
static RrController *controller(void)
{
    for (UIScene *s in UIApplication.sharedApplication.connectedScenes)
        if ([s.delegate isKindOfClass:[RrScene class]])
            return ((RrScene *)s.delegate).controller;
    return nil;
}

/* The game waits until the player has read it. */
void host_message_box(const char *text, const char *caption)
{
    @autoreleasepool {
        NSString *t = @(text ? text : ""), *c = @(caption ? caption : s_app_title);
        dispatch_semaphore_t read = dispatch_semaphore_create(0);
        fprintf(stderr, "%s: %s\n", c.UTF8String, t.UTF8String);
        dispatch_async(dispatch_get_main_queue(), ^{
            UIViewController *top = controller();
            UIAlertController *a = [UIAlertController alertControllerWithTitle:c message:t
                                                                preferredStyle:UIAlertControllerStyleAlert];
            [a addAction:[UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault
                                                handler:^(UIAlertAction *x) {
                (void)x;
                dispatch_semaphore_signal(read);
            }]];
            if (top)
                [top presentViewController:a animated:YES completion:nil];
            else
                dispatch_semaphore_signal(read);
        });
        dispatch_semaphore_wait(read, DISPATCH_TIME_FOREVER);
    }
}

void host_text_input(int on)
{
    dispatch_async(dispatch_get_main_queue(), ^{
        if (s_typing == (on != 0))
            return;
        s_typing = on != 0;             /* first: it tells whose wish it is when the view gives the keys up */
        [controller() takeKeys];
    });
}

void host_touch_feedback(void)
{
    dispatch_async(dispatch_get_main_queue(), ^{
        static UIImpactFeedbackGenerator *g;
        if (!g)
            g = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleLight];
        [g impactOccurred];
        [g prepare];
    });
}
