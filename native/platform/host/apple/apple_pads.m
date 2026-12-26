/* apple_pads.m: game controllers on macOS and iOS, through GameController, and their motors and the iPhone's own, through
 * CoreHaptics. */
#import <CoreHaptics/CoreHaptics.h>
#import <Foundation/Foundation.h>
#import <GameController/GameController.h>

#include "host/host.h"

/* Any controller the system knows: the one used last, else the first with a full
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

/* ---- motors ----
   CoreHaptics has no motors, only patterns: each of them plays one without end, whose strength is turned up and down. All
   of it is on a queue of its own, since starting an engine can take longer than a picture lasts. */
@interface RrMotor : NSObject
- (instancetype)initWithEngine:(CHHapticEngine *)engine sharpness:(float)sharpness;
- (void)run:(float)level;
@end

static dispatch_queue_t motor_queue(void)
{
    static dispatch_queue_t q;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ q = dispatch_queue_create("rumble", DISPATCH_QUEUE_SERIAL); });
    return q;
}

@implementation RrMotor {
    CHHapticEngine *_engine;
    id<CHHapticPatternPlayer> _player;  /* while it runs */
    float _sharpness;
}

- (instancetype)initWithEngine:(CHHapticEngine *)engine sharpness:(float)sharpness
{
    if (!engine || !(self = [super init]))
        return nil;
    _engine = engine;
    _sharpness = sharpness;
    engine.playsHapticsOnly = YES;      /* the sound is not its business */
    __weak RrMotor *me = self;
    engine.stoppedHandler = ^(CHHapticEngineStoppedReason why) {
        (void)why;
        dispatch_async(motor_queue(), ^{ [me lost]; });
    };
    engine.resetHandler = ^{ dispatch_async(motor_queue(), ^{ [me lost]; }); };
    return self;
}

- (void)lost
{
    _player = nil;                      /* the next run starts the engine again */
}

- (BOOL)start:(float)level
{
    CHHapticEventParameter *full = [[CHHapticEventParameter alloc]
        initWithParameterID:CHHapticEventParameterIDHapticIntensity value:1];
    CHHapticEventParameter *sharp = [[CHHapticEventParameter alloc]
        initWithParameterID:CHHapticEventParameterIDHapticSharpness value:_sharpness];
    CHHapticEvent *e = [[CHHapticEvent alloc] initWithEventType:CHHapticEventTypeHapticContinuous
                                                     parameters:@[ full, sharp ] relativeTime:0
                                                       duration:GCHapticDurationInfinite];
    CHHapticDynamicParameter *to = [[CHHapticDynamicParameter alloc]
        initWithParameterID:CHHapticDynamicParameterIDHapticIntensityControl value:level relativeTime:0];
    CHHapticPattern *p = [[CHHapticPattern alloc] initWithEvents:@[ e ] parameters:@[ to ] error:nil];
    if (!p || ![_engine startAndReturnError:nil])
        return NO;
    _player = [_engine createPlayerWithPattern:p error:nil];
    if (![_player startAtTime:CHHapticTimeImmediate error:nil])
        _player = nil;
    return _player != nil;
}

- (void)run:(float)level
{
    if (level <= 0) {
        [_player stopAtTime:CHHapticTimeImmediate error:nil];
        _player = nil;
        return;
    }
    if (_player) {
        CHHapticDynamicParameter *to = [[CHHapticDynamicParameter alloc]
            initWithParameterID:CHHapticDynamicParameterIDHapticIntensityControl value:level relativeTime:0];
        if ([_player sendParameters:@[ to ] atTime:CHHapticTimeImmediate error:nil])
            return;
        _player = nil;
    }
    [self start:level];
}
@end

/* the controller's: the heavy motor is in its left handle, the light one in its right; or one for both */
void host_pad_rumble(float heavy, float light)
{
    GCController *c;
    @autoreleasepool {
        c = playing();
    }
    dispatch_async(motor_queue(), ^{
        static GCController *of;
        static RrMotor *left, *right, *both;
        if (c != of) {
            [left run:0];
            [right run:0];
            [both run:0];
            left = right = both = nil;
            of = c;
            NSSet<GCHapticsLocality> *there = c.haptics.supportedLocalities;
            if ([there containsObject:GCHapticsLocalityLeftHandle] && [there containsObject:GCHapticsLocalityRightHandle]) {
                left = [[RrMotor alloc] initWithEngine:[c.haptics createEngineWithLocality:GCHapticsLocalityLeftHandle]
                                             sharpness:0];
                right = [[RrMotor alloc] initWithEngine:[c.haptics createEngineWithLocality:GCHapticsLocalityRightHandle]
                                              sharpness:0.7f];
            } else {
                both = [[RrMotor alloc] initWithEngine:[c.haptics createEngineWithLocality:GCHapticsLocalityDefault]
                                             sharpness:0.3f];
            }
        }
        [left run:heavy];
        [right run:light];
        [both run:MAX(heavy, light * 0.7f)];
    });
}

#if TARGET_OS_IPHONE
int host_phone_can_rumble(void)
{
    static int can = -1;
    if (can < 0)
        can = CHHapticEngine.capabilitiesForHardware.supportsHaptics;
    return can;
}

void host_phone_rumble(float heavy, float light)
{
    dispatch_async(motor_queue(), ^{
        static RrMotor *own;
        if (!own)
            own = [[RrMotor alloc] initWithEngine:[[CHHapticEngine alloc] initAndReturnError:nil] sharpness:0.3f];
        [own run:MAX(heavy, light * 0.7f)];
    });
}
#endif
