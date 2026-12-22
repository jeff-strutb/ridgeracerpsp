/* apple_pads.m: game controllers on macOS and iOS, through GameController. */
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
