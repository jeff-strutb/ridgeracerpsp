/* host_macos.m: the macOS host: a Cocoa window, the keyboard and game controllers, Core Audio out.
 *
 * The game keeps its own loop on the main thread, so this host never runs [NSApp run]: each
 * host_poll_event drains Cocoa's queue itself. The Metal renderer draws into the window's
 * CAMetalLayer (host_window_handle).
 */
#import <AudioToolbox/AudioToolbox.h>
#import <Cocoa/Cocoa.h>
#import <GameController/GameController.h>
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#include <sys/stat.h>

#include "host/host.h"

static char s_save[1024], s_res[1024], s_locale[64];
static const char *s_app_dir = "Ridge Racer", *s_app_title = "Ridge Racer";

void host_set_app_name(const char *dir, const char *title)
{
    if (dir)
        s_app_dir = dir;
    if (title)
        s_app_title = title;
}

/* ---- the event queue the host fills and host_poll_event drains ---- */
#define QMAX 256
static host_event s_q[QMAX];
static int s_qh, s_qt;
static uint8_t s_down[128];             /* by mac key code: held */

static void qpush(int type, int vk, int down, int ch)
{
    int n = (s_qt + 1) % QMAX;
    if (n != s_qh) {
        s_q[s_qt] = (host_event){ type, vk, down, ch };
        s_qt = n;
    }
}

/* ---- process ---- */
@interface RrAppDelegate : NSObject <NSApplicationDelegate>
@end
@implementation RrAppDelegate
/* Quit (the menu, the Dock, logging out): the game ends its own loop */
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)app
{
    (void)app;
    qpush(HOST_EV_CLOSE, 0, 0, 0);
    return NSTerminateCancel;
}
- (BOOL)applicationSupportsSecureRestorableState:(NSApplication *)app { (void)app; return YES; }
@end
static RrAppDelegate *s_app_delegate;

void host_init(int argc, char **argv)
{
    const char *e;
    (void)argc;
    (void)argv;
    @autoreleasepool {
        NSMenu *bar, *menu;
        NSMenuItem *item;
        [NSApplication sharedApplication];
        s_app_delegate = [RrAppDelegate new];
        [NSApp setDelegate:s_app_delegate];

        bar = [NSMenu new];
        menu = [NSMenu new];
        [menu addItemWithTitle:[NSString stringWithFormat:@"Hide %s", s_app_title]
                        action:@selector(hide:) keyEquivalent:@"h"];
        [menu addItem:[NSMenuItem separatorItem]];
        [menu addItemWithTitle:[NSString stringWithFormat:@"Quit %s", s_app_title]
                        action:@selector(terminate:) keyEquivalent:@"q"];
        item = [NSMenuItem new];
        [item setSubmenu:menu];
        [bar addItem:item];
        menu = [[NSMenu alloc] initWithTitle:@"View"];
        item = [menu addItemWithTitle:@"Enter Full Screen" action:@selector(toggleFullScreen:) keyEquivalent:@"f"];
        [item setKeyEquivalentModifierMask:NSEventModifierFlagControl | NSEventModifierFlagCommand];
        item = [NSMenuItem new];
        [item setSubmenu:menu];
        [bar addItem:item];
        [NSApp setMainMenu:bar];

        e = getenv("RR_SAVEDIR");
        if (e && e[0]) {
            snprintf(s_save, sizeof s_save, "%s", e);
        } else {
            NSString *base = [NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask,
                                                                  YES) firstObject];
            snprintf(s_save, sizeof s_save, "%s/%s", base ? [base fileSystemRepresentation] : ".", s_app_dir);
        }
        host_mkdir(s_save);
        e = getenv("RR_RESDIR");
        if (e && e[0]) {
            snprintf(s_res, sizeof s_res, "%s", e);
        } else {
            NSString *r = [[NSBundle mainBundle] resourcePath];
            snprintf(s_res, sizeof s_res, "%s", r ? [r fileSystemRepresentation] : ".");
        }
        {
            NSString *l = [[NSLocale preferredLanguages] firstObject];
            snprintf(s_locale, sizeof s_locale, "%s", l ? [l UTF8String] : "en");
        }
    }
}

void host_shutdown(void)
{
    host_audio_close();
    host_window_close();
}

const char *host_save_dir(void) { return s_save; }
const char *host_resource_dir(void) { return s_res; }
const char *host_locale(void) { return s_locale; }

/* ---- keys: mac virtual key -> Win32 virtual key ---- */
static const struct { uint16_t mac; uint8_t vk; } k_keys[] = {
    { 0x35, 0x1B }, { 0x24, 0x0D }, { 0x4C, 0x0D }, { 0x31, 0x20 },
    { 0x30, 0x09 }, { 0x33, 0x08 },
    { 0x7B, 0x25 }, { 0x7C, 0x27 }, { 0x7E, 0x26 }, { 0x7D, 0x28 },
    { 0x38, 0x10 }, { 0x3C, 0x10 }, { 0x3B, 0x11 }, { 0x3E, 0x11 },
    { 0x3A, 0x12 }, { 0x3D, 0x12 },
    { 0x00, 'A' }, { 0x0B, 'B' }, { 0x08, 'C' }, { 0x02, 'D' },
    { 0x0E, 'E' }, { 0x03, 'F' }, { 0x05, 'G' }, { 0x04, 'H' },
    { 0x22, 'I' }, { 0x26, 'J' }, { 0x28, 'K' }, { 0x25, 'L' },
    { 0x2E, 'M' }, { 0x2D, 'N' }, { 0x1F, 'O' }, { 0x23, 'P' },
    { 0x0C, 'Q' }, { 0x0F, 'R' }, { 0x01, 'S' }, { 0x11, 'T' },
    { 0x20, 'U' }, { 0x09, 'V' }, { 0x0D, 'W' }, { 0x07, 'X' },
    { 0x10, 'Y' }, { 0x06, 'Z' },
    { 0x12, '1' }, { 0x13, '2' }, { 0x14, '3' }, { 0x15, '4' },
    { 0x17, '5' }, { 0x16, '6' }, { 0x1A, '7' }, { 0x1C, '8' },
    { 0x19, '9' }, { 0x1D, '0' },
    { 0x7A, 0x70 }, { 0x78, 0x71 }, { 0x63, 0x72 }, { 0x76, 0x73 },
    { 0x60, 0x74 }, { 0x61, 0x75 }, { 0x62, 0x76 }, { 0x64, 0x77 },
    { 0x65, 0x78 }, { 0x6D, 0x79 }, { 0x67, 0x7A }, { 0x6F, 0x7B },
    { 0x32, 0xC0 }, { 0x1B, 0xBD }, { 0x18, 0xBB }, { 0x21, 0xDB },
    { 0x1E, 0xDD }, { 0x2A, 0xDC }, { 0x29, 0xBA }, { 0x27, 0xDE },
    { 0x2B, 0xBC }, { 0x2F, 0xBE }, { 0x2C, 0xBF },
    { 0x73, 0x24 }, { 0x74, 0x21 }, { 0x77, 0x23 }, { 0x79, 0x22 },
    { 0x72, 0x2D }, { 0x75, 0x2E },
    { 0x52, 0x60 }, { 0x53, 0x61 }, { 0x54, 0x62 }, { 0x55, 0x63 },
    { 0x56, 0x64 }, { 0x57, 0x65 }, { 0x58, 0x66 }, { 0x59, 0x67 },
    { 0x5B, 0x68 }, { 0x5C, 0x69 }, { 0x41, 0x6E }, { 0x43, 0x6A },
    { 0x45, 0x6B }, { 0x4E, 0x6D }, { 0x4B, 0x6F },
};

static void key_event(uint16_t mac, int down)
{
    size_t i;
    if (mac < 128) {
        if (s_down[mac] == down)
            return;                     /* auto-repeat and modifier duplicates */
        s_down[mac] = (uint8_t)down;
    }
    for (i = 0; i < sizeof k_keys / sizeof k_keys[0]; i++)
        if (k_keys[i].mac == mac) {
            qpush(HOST_EV_KEY, k_keys[i].vk, down, 0);
            return;
        }
}

static void keys_up(void)
{
    int i;
    for (i = 0; i < 128; i++)
        if (s_down[i])
            key_event((uint16_t)i, 0);
}

/* ---- the window ---- */
@interface RrView : NSView
@end
@interface RrWindowDelegate : NSObject <NSWindowDelegate>
@end

static NSWindow *s_win;
static RrView *s_view;
static CAMetalLayer *s_layer;
static RrWindowDelegate *s_delegate;
static id s_awake;                      /* keeps the display on: a pad does not count as activity */

@implementation RrView
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent *)ev { (void)ev; return YES; }
/* no pointer over the picture in full screen */
- (void)resetCursorRects
{
    static NSCursor *blank;
    if (!host_window_is_fullscreen())
        return;
    if (!blank)
        blank = [[NSCursor alloc] initWithImage:[[NSImage alloc] initWithSize:NSMakeSize(1, 1)] hotSpot:NSZeroPoint];
    [self addCursorRect:[self bounds] cursor:blank];
}
- (BOOL)wantsUpdateLayer { return YES; }
/* the layer's drawable follows the window's pixels, whoever draws into it */
- (void)setFrameSize:(NSSize)size
{
    int w, h;
    [super setFrameSize:size];
    host_window_pixels(&w, &h);
}
- (void)viewDidChangeBackingProperties
{
    int w, h;
    [super viewDidChangeBackingProperties];
    host_window_pixels(&w, &h);
}
- (void)keyDown:(NSEvent *)ev
{
    NSEventModifierFlags f = [ev modifierFlags];
    NSString *c;
    NSUInteger i;
    if (f & NSEventModifierFlagCommand)
        return;
    if (([ev keyCode] == 0x24 && (f & NSEventModifierFlagOption)) || [ev keyCode] == 0x67) {
        if (![ev isARepeat])            /* Option+Return and F11, as Alt+Enter elsewhere */
            host_window_fullscreen(!host_window_is_fullscreen());
        return;
    }
    [NSCursor setHiddenUntilMouseMoves:YES];
    key_event([ev keyCode], 1);
    c = [ev characters];
    for (i = 0; i < [c length]; i++) {
        unichar ch = [c characterAtIndex:i];
        if (ch == 0x7F)
            ch = 8;                     /* the Mac's Delete key is Backspace */
        if (ch == 8 || ch == 13 || ch == 27 || (ch >= 0x20 && (ch < 0xD800 || ch >= 0xE000) && (ch < 0xF700 || ch > 0xF8FF)))
            qpush(HOST_EV_CHAR, 0, 1, ch);
    }
}
- (void)keyUp:(NSEvent *)ev { key_event([ev keyCode], 0); }
- (void)flagsChanged:(NSEvent *)ev
{
    /* a modifier's own key code: down when its flag is now set */
    NSEventModifierFlags f = [ev modifierFlags];
    uint16_t k = [ev keyCode];
    int down;
    switch (k) {
    case 0x38: case 0x3C: down = (f & NSEventModifierFlagShift) != 0; break;
    case 0x3B: case 0x3E: down = (f & NSEventModifierFlagControl) != 0; break;
    case 0x3A: case 0x3D: down = (f & NSEventModifierFlagOption) != 0; break;
    default: return;
    }
    key_event(k, down);
}
@end

@implementation RrWindowDelegate
- (BOOL)windowShouldClose:(NSWindow *)w
{
    (void)w;
    qpush(HOST_EV_CLOSE, 0, 0, 0);
    return NO;                          /* the game ends its own loop */
}
- (void)windowDidBecomeKey:(NSNotification *)n { (void)n; qpush(HOST_EV_FOCUS, 0, 1, 0); }
- (void)windowDidResignKey:(NSNotification *)n
{
    (void)n;
    keys_up();                          /* keys held when focus leaves would stay down for good */
    qpush(HOST_EV_FOCUS, 0, 0, 0);
}
- (void)windowDidEnterFullScreen:(NSNotification *)n { (void)n; [s_win invalidateCursorRectsForView:s_view]; }
- (void)windowDidExitFullScreen:(NSNotification *)n { (void)n; [s_win invalidateCursorRectsForView:s_view]; }
@end

int host_window_open(int width, int height, int fullscreen, const char *title)
{
    @autoreleasepool {
        NSRect vis = [[NSScreen mainScreen] visibleFrame], r;
        if (s_win)
            return 1;
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        [NSApp finishLaunching];
        if (vis.size.width > 0 && (width > vis.size.width || height + 28 > vis.size.height)) {
            double k = fmin(vis.size.width / width, (vis.size.height - 28) / height);
            width = (int)(width * k);
            height = (int)(height * k);
        }
        r = NSMakeRect(0, 0, width, height);
        s_win = [[NSWindow alloc] initWithContentRect:r
                                            styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                                                      NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable
                                              backing:NSBackingStoreBuffered
                                                defer:NO];
        if (!s_win)
            return 0;
        [s_win setReleasedWhenClosed:NO];
        [s_win setTitle:[NSString stringWithUTF8String:title ? title : s_app_title]];
        [s_win setContentMinSize:NSMakeSize(120, 120)];
        [s_win setCollectionBehavior:NSWindowCollectionBehaviorFullScreenPrimary];
        [s_win setBackgroundColor:[NSColor blackColor]];
        s_view = [[RrView alloc] initWithFrame:r];
        s_layer = [CAMetalLayer layer];
        [s_layer setPixelFormat:MTLPixelFormatBGRA8Unorm];
        [s_layer setFramebufferOnly:YES];
        [s_layer setBackgroundColor:CGColorGetConstantColor(kCGColorBlack)];
        [s_view setLayer:s_layer];
        [s_view setWantsLayer:YES];
        [s_win setContentView:s_view];
        s_delegate = [RrWindowDelegate new];
        [s_win setDelegate:s_delegate];
        s_awake = [[NSProcessInfo processInfo]
            beginActivityWithOptions:NSActivityUserInitiated | NSActivityIdleDisplaySleepDisabled | NSActivityLatencyCritical
                              reason:@"a race"];
        host_window_pixels(&width, &height);
        [s_win center];
        [s_win makeFirstResponder:s_view];
        if (getenv("RR_NOACTIVATE")) {  /* started in the background, it stays there */
            [s_win orderFront:nil];
        } else {
            [s_win makeKeyAndOrderFront:nil];
            [NSApp activateIgnoringOtherApps:YES];
        }
        if (fullscreen)
            [s_win toggleFullScreen:nil];
    }
    return 1;
}

void host_window_close(void)
{
    @autoreleasepool {
        if (s_win) {
            [[NSProcessInfo processInfo] endActivity:s_awake];
            s_awake = nil;
            [s_win setDelegate:nil];
            [s_win orderOut:nil];
            [s_win close];
            s_win = nil;
            s_view = nil;
            s_layer = nil;
        }
    }
}

int host_window_visible(void)
{
    return s_win && ([s_win occlusionState] & NSWindowOcclusionStateVisible) != 0;
}

int host_window_is_fullscreen(void) { return s_win && ([s_win styleMask] & NSWindowStyleMaskFullScreen) != 0; }

void host_window_fullscreen(int on)
{
    if (s_win && !on != !host_window_is_fullscreen())
        [s_win toggleFullScreen:nil];
}

double host_display_hz(void)
{
    NSScreen *s = s_win ? [s_win screen] : nil;
    return s ? (double)[s maximumFramesPerSecond] : 0.0;
}

void *host_window_handle(void) { return (__bridge void *)s_layer; }

/* The layer's drawable is kept at the view's size in pixels: a renderer draws one pixel per window
   pixel. */
void host_window_pixels(int *w, int *h)
{
    CGFloat sc;
    CGSize b, want;
    *w = *h = 0;
    if (!s_layer || !s_win)
        return;
    sc = [s_win backingScaleFactor];
    b = [s_view bounds].size;
    want = CGSizeMake(floor(b.width * sc + 0.5), floor(b.height * sc + 0.5));
    if (want.width < 1 || want.height < 1)
        return;
    if ([s_layer contentsScale] != sc)
        [s_layer setContentsScale:sc];
    if (!CGSizeEqualToSize([s_layer drawableSize], want))
        [s_layer setDrawableSize:want];
    *w = (int)want.width;
    *h = (int)want.height;
}

int host_poll_event(host_event *ev, uint32_t wait_ms)
{
    @autoreleasepool {
        NSDate *until = wait_ms == 0 ? [NSDate distantPast]
                      : wait_ms == 0xFFFFFFFFu ? [NSDate distantFuture]
                      : [NSDate dateWithTimeIntervalSinceNow:wait_ms / 1000.0];
        while (s_win && s_qh == s_qt) {
            NSEvent *e = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:until
                                               inMode:NSDefaultRunLoopMode dequeue:YES];
            if (!e)
                break;
            /* Cocoa sends no key-up for a key let go while Command is held */
            if ([e type] == NSEventTypeKeyUp && ([e modifierFlags] & NSEventModifierFlagCommand))
                key_event([e keyCode], 0);
            [NSApp sendEvent:e];
            until = [NSDate distantPast];       /* the rest of what is queued, no more waiting */
        }
    }
    if (s_qh == s_qt)
        return 0;
    *ev = s_q[s_qh];
    s_qh = (s_qh + 1) % QMAX;
    return 1;
}

void host_message_box(const char *text, const char *caption)
{
    fprintf(stderr, "%s: %s\n", caption ? caption : s_app_title, text ? text : "");
    @autoreleasepool {
        NSAlert *a;
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        [NSApp activateIgnoringOtherApps:YES];
        a = [NSAlert new];
        [a setMessageText:[NSString stringWithUTF8String:caption ? caption : s_app_title]];
        [a setInformativeText:[NSString stringWithUTF8String:text ? text : ""]];
        [a runModal];
    }
}

/* ---- audio out: the default output unit pulling the platform's mixer ---- */
static AudioComponentInstance s_unit;
static host_audio_fn s_afn;
static void *s_auser;

static OSStatus render(void *ref, AudioUnitRenderActionFlags *flags, const AudioTimeStamp *ts, UInt32 bus,
                       UInt32 frames, AudioBufferList *io)
{
    (void)ref; (void)flags; (void)ts; (void)bus;
    s_afn((float *)io->mBuffers[0].mData, (int)frames, s_auser);
    return noErr;
}

static int s_audio_off;
void host_audio_enable(int on) { s_audio_off = !on; }

int host_audio_open(int rate, host_audio_fn fn, void *user)
{
    AudioComponentDescription desc = { kAudioUnitType_Output, kAudioUnitSubType_DefaultOutput,
                                       kAudioUnitManufacturer_Apple, 0, 0 };
    AudioStreamBasicDescription fmt;
    AURenderCallbackStruct cb = { render, NULL };
    AudioComponent comp;
    if (s_unit)
        return 1;
    if (s_audio_off)
        return 0;
    comp = AudioComponentFindNext(NULL, &desc);
    if (!comp || AudioComponentInstanceNew(comp, &s_unit) != noErr) {
        s_unit = NULL;
        return 0;
    }
    memset(&fmt, 0, sizeof fmt);
    fmt.mSampleRate = rate;
    fmt.mFormatID = kAudioFormatLinearPCM;
    fmt.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked;
    fmt.mFramesPerPacket = 1;
    fmt.mChannelsPerFrame = 2;
    fmt.mBitsPerChannel = 32;
    fmt.mBytesPerFrame = 8;
    fmt.mBytesPerPacket = 8;
    s_afn = fn;
    s_auser = user;
    if (AudioUnitSetProperty(s_unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &fmt, sizeof fmt) != noErr ||
        AudioUnitSetProperty(s_unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof cb) != noErr ||
        AudioUnitInitialize(s_unit) != noErr || AudioOutputUnitStart(s_unit) != noErr) {
        AudioComponentInstanceDispose(s_unit);
        s_unit = NULL;
        return 0;
    }
    return 1;
}

void host_audio_close(void)
{
    if (s_unit) {
        AudioOutputUnitStop(s_unit);
        AudioUnitUninitialize(s_unit);
        AudioComponentInstanceDispose(s_unit);
        s_unit = NULL;
    }
}

/* ---- game controllers ---- */
/* Any controller macOS knows, through GameController: the one used last, else the first with a full
   set of controls. One connected while the game runs is there at the next read. */
static GCController *playing(void)
{
    GCController *c = GCController.current;
    if (c.extendedGamepad)
        return c;
    for (GCController *k in GCController.controllers)
        if (k.extendedGamepad)
            return k;
    return nil;
}

static int kind_of(GCController *c)
{
    NSString *s = c.productCategory;
    if ([s hasPrefix:@"DualSense"] || [s hasPrefix:@"DualShock"])
        return HOST_PADS_PLAYSTATION;
    if ([s containsString:@"Switch"] || [s containsString:@"Joy-Con"] || [s containsString:@"Nintendo"])
        return HOST_PADS_NINTENDO;
    return HOST_PADS_XBOX;
}

int host_pad_kind(char *name, int n)
{
    @autoreleasepool {
        GCController *c = playing();
        const char *s = c.vendorName.UTF8String;
        if (n > 0)
            name[0] = 0;
        if (!c)
            return HOST_PADS_NONE;
        snprintf(name, (size_t)n, "%s", s && *s ? s : "Controller");
        return kind_of(c);
    }
}

int host_pad_read(host_pad *o)
{
    @autoreleasepool {
        GCController *c = playing();
        GCExtendedGamepad *g = c.extendedGamepad;
        GCControllerButtonInput *south, *east, *west, *north;
        unsigned b = 0;
        memset(o, 0, sizeof *o);
        if (!g)
            return 0;
        south = g.buttonA;
        east = g.buttonB;
        west = g.buttonX;
        north = g.buttonY;
        if (kind_of(c) == HOST_PADS_NINTENDO && [g.buttonA.unmappedSfSymbolsName hasPrefix:@"a."]) {
            south = g.buttonB;          /* named by what is printed on them: Nintendo's A is on the right */
            east = g.buttonA;
            west = g.buttonY;
            north = g.buttonX;
        }
        o->lx = g.leftThumbstick.xAxis.value;
        o->ly = -g.leftThumbstick.yAxis.value;
        o->rx = g.rightThumbstick.xAxis.value;
        o->ry = -g.rightThumbstick.yAxis.value;
        o->lt = g.leftTrigger.value;
        o->rt = g.rightTrigger.value;
        if (south.pressed) b |= HOST_PAD_A;
        if (east.pressed) b |= HOST_PAD_B;
        if (west.pressed) b |= HOST_PAD_X;
        if (north.pressed) b |= HOST_PAD_Y;
        if (g.leftShoulder.pressed) b |= HOST_PAD_LB;
        if (g.rightShoulder.pressed) b |= HOST_PAD_RB;
        if (g.buttonOptions.pressed) b |= HOST_PAD_VIEW;
        if (g.buttonMenu.pressed) b |= HOST_PAD_MENU;
        if (g.leftThumbstickButton.pressed) b |= HOST_PAD_L3;
        if (g.rightThumbstickButton.pressed) b |= HOST_PAD_R3;
        if (o->lt > 0.33f) b |= HOST_PAD_LT;
        if (o->rt > 0.33f) b |= HOST_PAD_RT;
        if (g.dpad.up.pressed) b |= HOST_PAD_UP;
        if (g.dpad.right.pressed) b |= HOST_PAD_RIGHT;
        if (g.dpad.down.pressed) b |= HOST_PAD_DOWN;
        if (g.dpad.left.pressed) b |= HOST_PAD_LEFT;
        o->buttons = b;
        return 1;
    }
}
