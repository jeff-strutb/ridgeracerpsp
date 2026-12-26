/* main.m: the release builder's macOS front end (AppKit).
 *
 *   1 what to build for: the Mac, the iPhone and iPad (signed with the player's own Xcode signing when this Mac
 *     has it, else an unsigned .ipa), or Android (an .apk)
 *   2 the player's own disc image, checked by MD5, and the folder to build into
 *   3 the build (core/build.c), with progress
 *   4 the result: the app, .ipa or .apk, or what went wrong
 *
 * Arguments fill in the choices, and --build builds in the terminal with no window (core/cli.c):
 *   --target mac|ios|android  --dest DIR  --disc FILE  --build
 * RB_SNAPSHOT=DIR writes each page the window shows to DIR as a PNG; with RB_SNAPSHOT_QUIT set it shows every
 * page once, off the screen, and quits.
 */
#import <Cocoa/Cocoa.h>
#include <stdlib.h>
#include <string.h>
#include "rb.h"

/* the pieces in Resources/payload */
int rb_host_payload(const char *name, char *path, size_t n, char *err, size_t errlen)
{
    @autoreleasepool {
        NSDictionary<NSString *, NSString *> *map = @{ @"game": @"mac/app", @"ios-app": @"ios/app",
                                                       @"ios-sign": @"ios/ios_sign.sh", @"apk": @"android/game.apk" };
        NSString *rel = map[@(name)];
        NSString *src = rel ? [NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:
                                  [@"payload" stringByAppendingPathComponent:rel]] : nil;
        if (!src || ![NSFileManager.defaultManager fileExistsAtPath:src]) {
            snprintf(err, errlen, "the builder is missing its copy of the game (%s); download it again", name);
            return 0;
        }
        snprintf(path, n, "%s", src.fileSystemRepresentation);
        return 1;
    }
}

static const int kTargets[] = { RB_MACOS, RB_IOS, RB_ANDROID };

@interface Builder : NSObject <NSApplicationDelegate, NSWindowDelegate>
@property (strong) NSWindow *window;
@property int target;
@property (copy) NSString *signing;           /* the iPhone build's signing, nil: unsigned */
@property BOOL destChosen;                    /* else the target's own */
@property (copy) NSString *dest, *disc;
@property BOOL checking, building;
@property int page;
@property rb_check checked;
@property (strong) NSTextField *destLabel, *discRow, *status;
@property (strong) NSButton *buildButton;
@property (strong) NSProgressIndicator *bar;
@end

static volatile int g_cancel;                 /* the build's */
static rb_args g_args;
enum { WIDE = 540 };

static NSTextField *label(NSString *s, CGFloat size, BOOL bold)
{
    NSTextField *t = [NSTextField wrappingLabelWithString:s];
    t.font = bold ? [NSFont boldSystemFontOfSize:size] : [NSFont systemFontOfSize:size];
    t.selectable = YES;
    [t.widthAnchor constraintLessThanOrEqualToConstant:WIDE].active = YES;
    return t;
}

static NSTextField *mono(NSString *s)
{
    NSTextField *t = [NSTextField labelWithString:s];
    t.font = [NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightRegular];
    t.textColor = NSColor.secondaryLabelColor;
    t.lineBreakMode = NSLineBreakByTruncatingMiddle;
    t.selectable = YES;
    [t.widthAnchor constraintLessThanOrEqualToConstant:WIDE].active = YES;
    [t setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
    return t;
}

static NSStackView *vstack(NSArray<NSView *> *views, CGFloat spacing)
{
    NSStackView *s = [NSStackView stackViewWithViews:views];
    s.orientation = NSUserInterfaceLayoutOrientationVertical;
    s.alignment = NSLayoutAttributeLeading;
    s.spacing = spacing;
    return s;
}

static NSStackView *hstack(NSArray<NSView *> *views)
{
    NSStackView *s = [NSStackView stackViewWithViews:views];
    s.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    s.spacing = 8;
    return s;
}

static void on_main(dispatch_block_t b) { dispatch_async(dispatch_get_main_queue(), b); }

static void build_progress(void *ctx, double f, const char *s)
{
    Builder *b = (__bridge Builder *)ctx;
    NSString *str = s ? @(s) : nil;
    on_main(^{
        b.bar.doubleValue = f * 100;
        if (str && !g_cancel)
            b.status.stringValue = str;
    });
}

typedef struct Checking { void *builder; void *path; } Checking;

static void check_progress(void *ctx, double f, const char *s)
{
    Checking *c = ctx;
    Builder *b = (__bridge Builder *)c->builder;
    NSString *path = (__bridge NSString *)c->path;
    int percent = (int)(f * 100);
    (void)s;
    on_main(^{
        if (b.checking && [b.disc isEqualToString:path])
            b.discRow.stringValue = [NSString stringWithFormat:@"%@: checking, %d%%", path.lastPathComponent, percent];
    });
}

@implementation Builder

- (void)applicationDidFinishLaunching:(NSNotification *)n
{
    NSMenu *bar = [NSMenu new], *app = [NSMenu new];
    NSMenuItem *item = [NSMenuItem new];
    char who[512];
    [app addItemWithTitle:@"Quit " RB_BUILDER action:@selector(terminate:) keyEquivalent:@"q"];
    item.submenu = app;
    [bar addItem:item];
    NSApp.mainMenu = bar;

    self.target = g_args.target;
    self.dest = @(g_args.dest);
    self.destChosen = [NSProcessInfo.processInfo.arguments containsObject:@"--dest"];
    if (g_args.disc[0])
        self.disc = @(g_args.disc);
    self.signing = rb_ios_signing(who, sizeof who) ? @(who) : nil;
    self.window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 620, 470)
                                              styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable
                                                backing:NSBackingStoreBuffered defer:NO];
    self.window.title = @RB_BUILDER;
    self.window.delegate = self;
    self.window.releasedWhenClosed = NO;
    [self.window center];
    if (getenv("RB_SNAPSHOT") && getenv("RB_SNAPSHOT_QUIT")) {
        [self showEveryPage];
        return;
    }
    [self showTarget:nil];
    [self.window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)a { return YES; }

/* a build is stopped first; it cleans up after itself, and then the program ends */
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)a
{
    if (!self.building)
        return NSTerminateNow;
    [self cancelBuild:nil];
    return NSTerminateLater;
}

- (BOOL)windowShouldClose:(NSWindow *)w
{
    if (!self.building)
        return YES;
    [NSApp terminate:nil];
    return NO;
}

- (void)setPage:(NSView *)content buttons:(NSArray<NSButton *> *)buttons
{
    NSBox *root = [NSBox new];                      /* (a box for its background, which a snapshot then has too) */
    NSStackView *bb = hstack(buttons);
    root.boxType = NSBoxCustom;
    root.borderWidth = 0;
    root.titlePosition = NSNoTitle;
    root.fillColor = NSColor.windowBackgroundColor;
    content.translatesAutoresizingMaskIntoConstraints = NO;
    bb.translatesAutoresizingMaskIntoConstraints = NO;
    [root addSubview:content];
    [root addSubview:bb];
    [NSLayoutConstraint activateConstraints:@[
        [content.topAnchor constraintEqualToAnchor:root.topAnchor constant:24],
        [content.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:28],
        [content.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-28],
        [bb.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-20],
        [bb.bottomAnchor constraintEqualToAnchor:root.bottomAnchor constant:-20],
        [content.bottomAnchor constraintLessThanOrEqualToAnchor:bb.topAnchor constant:-16],
    ]];
    self.window.contentView = root;
    [self snapshot];
}

- (void)writeSnapshot
{
    static int n;
    NSView *v = self.window.contentView;
    [v layoutSubtreeIfNeeded];
    NSRect r = v.bounds;
    NSBitmapImageRep *rep = [v bitmapImageRepForCachingDisplayInRect:r];
    [v cacheDisplayInRect:r toBitmapImageRep:rep];
    [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}]
        writeToFile:[@(getenv("RB_SNAPSHOT")) stringByAppendingPathComponent:[NSString stringWithFormat:@"page%02d.png", ++n]]
         atomically:YES];
}

- (void)snapshot
{
    if (getenv("RB_SNAPSHOT") && !getenv("RB_SNAPSHOT_QUIT"))
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 300 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{ [self writeSnapshot]; });
}

/* the pages with made-up contents, for looking at them */
- (void)showEveryPage
{
    rb_check good = { .match = 1, .ok = 1, .md5 = RB_DISC_MD5, .note = RB_DISC_NAME "." }, bad = { .md5 = "0123456789abcdef0123456789abcdef" };
    snprintf(bad.note, sizeof bad.note, "It cannot be built from: this is the disc UCES-00002; the port needs Ridge Racer for the "
                                        "USA, ULUS-10001.");
    [self showTarget:nil];
    [self writeSnapshot];
    for (int i = 0; i < 2; i++) {
        self.disc = @"/Users/player/Ridge Racer (USA).iso";
        self.checked = i ? bad : good;
        [self showDisc:nil];
        [self writeSnapshot];
    }
    [self showBuild];
    self.bar.doubleValue = 40;
    self.status.stringValue = @"Converting cars, courses, menus and sounds (512 of 868)";
    [self writeSnapshot];
    for (int i = 0; i < 3; i++) {
        self.target = kTargets[i];
        [self showResult:1 error:@"" output:[@"/Users/player/Downloads/" stringByAppendingString:@(rb_output_name(self.target))]];
        [self writeSnapshot];
    }
    [self showResult:0 error:@"there is not enough room in /Users/player/Downloads" output:@""];
    [self writeSnapshot];
    exit(0);
}

- (NSButton *)button:(NSString *)t action:(SEL)a { return [NSButton buttonWithTitle:t target:self action:a]; }

/* ---- 1: what to build for ---- */
- (void)showTarget:(id)s
{
    static NSString *const kTitle[] = { @"Mac", @"iPhone and iPad (an .ipa)", @"Android (an .apk)" };
    static NSString *const kWhat[] = {
        @"An app for this Mac: macOS 12 or later, Apple silicon and Intel.",
        @"An app for iOS and iPadOS 16 or later, played by touch or with a game controller.",
        @"An app for Android 10 or later with Vulkan 1.1, on ARM (64-bit) or x86-64: the one .apk is for both. Played by touch or "
        @"with a game controller.",
    };
    NSMutableArray<NSView *> *rows = [NSMutableArray arrayWithArray:@[
        label(@RB_BUILDER, 20, YES),
        label(@RB_BUILDER " makes the native game of Ridge Racer (PSP, 2005) from your own copy of the disc: the decompilation's "
              @"C, compiled for your device, with no emulator. Choose what to build it for.", 13, NO) ]];
    self.page = 1;
    for (int i = 0; i < 3; i++) {
        NSButton *r = [NSButton radioButtonWithTitle:kTitle[i] target:self action:@selector(pickTarget:)];
        NSTextField *what = label(kWhat[i], 12, NO);
        r.tag = kTargets[i];
        r.state = self.target == kTargets[i] ? NSControlStateValueOn : NSControlStateValueOff;
        what.textColor = NSColor.secondaryLabelColor;
        [rows addObject:vstack(@[ r, what ], 2)];
        if (kTargets[i] == RB_IOS) {
            NSTextField *sign = label(self.signing
                ? [NSString stringWithFormat:@"Signed with your Xcode signing (%@), ready to install.", self.signing]
                : @"This Mac has no Xcode signing certificate with a provisioning profile, so the .ipa will be unsigned: you "
                  @"sign and install it yourself, for example with AltStore or Sideloadly.", 12, NO);
            sign.textColor = self.signing ? NSColor.secondaryLabelColor : NSColor.systemRedColor;
            [rows addObject:sign];
        }
    }
    NSButton *next = [self button:@"Continue" action:@selector(showDisc:)];
    next.keyEquivalent = @"\r";
    [self setPage:vstack(rows, 14) buttons:@[ next ]];
}

- (void)pickTarget:(NSButton *)b
{
    self.target = (int)b.tag;
    if (!self.destChosen) {
        char d[2048];
        rb_default_dest(self.target, d, sizeof d);
        self.dest = @(d);
    }
}

- (void)chooseDest:(id)s
{
    NSOpenPanel *p = [NSOpenPanel openPanel];
    p.canChooseDirectories = YES;
    p.canChooseFiles = NO;
    p.canCreateDirectories = YES;
    p.prompt = @"Choose";
    p.directoryURL = [NSURL fileURLWithPath:self.dest];
    [p beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r) {
        if (r == NSModalResponseOK) {
            self.dest = p.URL.path;
            self.destChosen = YES;
            self.destLabel.stringValue = self.dest;
        }
    }];
}

/* ---- 2: the player's disc image ---- */
- (void)showDisc:(id)s
{
    NSButton *b = [self button:@"Choose..." action:@selector(chooseFile:)];
    self.page = 2;
    self.discRow = [NSTextField wrappingLabelWithString:@"No file chosen"];
    self.discRow.font = [NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightRegular];
    self.discRow.textColor = NSColor.secondaryLabelColor;
    self.discRow.selectable = YES;
    [self.discRow.widthAnchor constraintLessThanOrEqualToConstant:WIDE].active = YES;
    self.destLabel = mono(self.dest);
    [self.destLabel.widthAnchor constraintLessThanOrEqualToConstant:WIDE - 100].active = YES;
    self.buildButton = [self button:@"Build" action:@selector(build:)];
    self.buildButton.keyEquivalent = @"\r";
    NSTextField *room = label(self.target == RB_IOS || self.target == RB_ANDROID
        ? @"The build takes about 2 GB, and 4 GB while it is made." : @"The build takes about 2 GB, and 3.2 GB while it is made.", 12, NO);
    room.textColor = NSColor.secondaryLabelColor;
    [self setPage:vstack(@[
        label(@"Your copy of the game", 20, YES),
        label(@"The game's data is copyrighted, so the builder cannot include it. Provide an image (.iso) of your own disc of Ridge "
              @"Racer for the USA (" RB_DISC_ID "). The build takes its cars, courses, music and movies from it; none of its "
              @"program code is used.", 13, NO),
        vstack(@[ hstack(@[ label(@"Ridge Racer: disc image", 13, YES), b ]),
                  mono(@"Expected MD5  " RB_DISC_MD5), self.discRow ], 4),
        vstack(@[ label(@"Build into:", 13, YES),
                  hstack(@[ self.destLabel, [self button:@"Choose..." action:@selector(chooseDest:)] ]), room ], 4),
    ], 16) buttons:@[ [self button:@"Back" action:@selector(showTarget:)], self.buildButton ]];
    if (self.disc && !self.checking && !self.checked.note[0])
        [self check:self.disc];
    [self showCheck];
}

- (void)showCheck
{
    rb_check c = self.checked;
    self.buildButton.enabled = self.disc && !self.checking && c.ok;
    if (!self.disc)
        return;
    if (self.checking) {
        self.discRow.stringValue = [NSString stringWithFormat:@"%@: checking...", self.disc.lastPathComponent];
        self.discRow.textColor = NSColor.secondaryLabelColor;
        return;
    }
    self.discRow.stringValue = [NSString stringWithFormat:@"%@\nYour file's MD5  %s  %@\n%s", self.disc.lastPathComponent,
        c.md5[0] ? c.md5 : "unknown", c.match ? @"✓ matches" : @"✗ does not match", c.note];
    self.discRow.textColor = c.match && c.ok ? NSColor.systemGreenColor : c.ok ? NSColor.systemOrangeColor : NSColor.systemRedColor;
}

- (void)chooseFile:(NSButton *)b
{
    NSOpenPanel *p = [NSOpenPanel openPanel];
    p.canChooseFiles = YES;
    p.canChooseDirectories = NO;
    p.message = @"Choose the image (.iso) of your Ridge Racer disc";
    [p beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r) {
        if (r == NSModalResponseOK)
            [self check:p.URL.path];
    }];
}

- (void)check:(NSString *)path
{
    self.disc = path;
    self.checking = YES;
    self.checked = (rb_check){ 0 };
    [self showCheck];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        rb_check c;
        Checking ctx = { (__bridge void *)self, (__bridge void *)path };
        char *file = strdup(path.fileSystemRepresentation);
        rb_check_disc(file, &c, check_progress, &ctx, NULL);
        free(file);
        on_main(^{
            if (![self.disc isEqualToString:path])      /* (another was chosen since) */
                return;
            self.checking = NO;
            self.checked = c;
            if (self.page == 2) {
                [self showCheck];
                [self snapshot];
            }
        });
    });
}

/* ---- 3: the build ---- */
- (void)build:(id)s
{
    char *dest = strdup(self.dest.fileSystemRepresentation), out[2048];
    rb_job job = { .target = self.target, .dest_dir = dest };
    int ours = 0, there = rb_output_exists(&job, &ours);
    rb_output_path(&job, out, sizeof out);
    free(dest);
    if (!there) {
        [self startBuild];
        return;
    }
    NSAlert *a = [NSAlert new];
    if (!ours) {
        a.messageText = [NSString stringWithFormat:@"%s already exists", rb_output_name(self.target)];
        a.informativeText = [NSString stringWithFormat:@"%s was not made by " RB_BUILDER ", so it will not be replaced. "
                                                       @"Move it away or choose another folder.", out];
        [a beginSheetModalForWindow:self.window completionHandler:nil];
        return;
    }
    a.messageText = [NSString stringWithFormat:@"Replace %s?", rb_output_name(self.target)];
    a.informativeText = [NSString stringWithFormat:@"An earlier build is at %s. %@", out,
        self.target == RB_MACOS ? @"Your saves are kept: they are in your Library, not in the app."
                                : @"Your saves are kept: they are with the app on the device, not in this file."];
    [a addButtonWithTitle:@"Replace"];
    [a addButtonWithTitle:@"Cancel"];
    [a beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r) {
        if (r == NSAlertFirstButtonReturn)
            [self startBuild];
    }];
}

- (void)showBuild
{
    self.page = 3;
    self.bar = [NSProgressIndicator new];
    self.bar.indeterminate = NO;
    self.bar.minValue = 0;
    self.bar.maxValue = 100;
    [self.bar.widthAnchor constraintEqualToConstant:WIDE].active = YES;
    self.status = label(@"Starting", 13, NO);
    [self setPage:vstack(@[ label([NSString stringWithFormat:@"Building " RB_PRODUCT " for %s", self.target == RB_MACOS ? "the Mac"
                                   : self.target == RB_IOS ? "the iPhone and iPad" : "Android"], 20, YES),
                            self.bar, self.status ], 14) buttons:@[ [self button:@"Cancel" action:@selector(cancelBuild:)] ]];
}

- (void)startBuild
{
    int target = self.target;
    /* the paths copied: fileSystemRepresentation's are autoreleased */
    char *dest = strdup(self.dest.fileSystemRepresentation), *disc = strdup(self.disc.fileSystemRepresentation);
    [self showBuild];
    g_cancel = 0;
    self.building = YES;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        rb_job job = { target, disc, dest };
        char err[1024] = "", out[2048];
        id awake = [NSProcessInfo.processInfo beginActivityWithOptions:NSActivityUserInitiated reason:@"Building the game"];
        int ok = rb_build(&job, build_progress, (__bridge void *)self, &g_cancel, err, sizeof err);
        [NSProcessInfo.processInfo endActivity:awake];
        rb_output_path(&job, out, sizeof out);
        free(dest);
        free(disc);
        NSString *e = @(err) ?: @"", *o = @(out);
        on_main(^{
            self.building = NO;
            [NSApp replyToApplicationShouldTerminate:YES];      /* (when quitting waits for this) */
            [self showResult:ok error:e output:o];
        });
    });
}

- (void)cancelBuild:(NSButton *)b
{
    g_cancel = 1;
    b.enabled = NO;
    self.status.stringValue = @"Stopping...";
}

/* ---- 4: the result ---- */
- (void)showResult:(int)ok error:(NSString *)err output:(NSString *)out
{
    self.page = 4;
    if (ok) {
        NSButton *show = [self button:@"Show in Finder" action:@selector(reveal:)];
        NSButton *done = [self button:@"Done" action:@selector(terminate:)], *play = nil;
        NSString *how;
        show.identifier = out;
        if (self.target == RB_IOS) {
            how = self.signing
                ? @"It is signed with your Xcode signing. Install it from Xcode (Window, Devices and Simulators: drag it onto the "
                  @"device's installed apps) or with Apple Configurator."
                : @"It is not signed: sign and install it yourself, for example with AltStore or Sideloadly.";
            how = [how stringByAppendingString:@"\n\nSaves stay on the device: installing a new build over the old one keeps them, "
                                               @"deleting the app deletes them."];
        } else if (self.target == RB_ANDROID) {
            how = @"Copy it to your phone or tablet and open it there; Android asks once whether to allow apps from where you "
                  @"opened it. From a computer: adb install -r \"Ridge Racer.apk\".\n\nIt is signed with a key made for you, kept in "
                  @"your Library (Application Support, " RB_BUILDER "). Builds from this Mac go over an installed one and keep its "
                  @"saves.";
        } else {
            play = [self button:@"Open the Game" action:@selector(play:)];
            play.identifier = out;
            how = @"It is played with the keyboard or a game controller; Escape, or both sticks pressed in, opens the pause "
                  @"menu, where the controls can be changed. Saves are in your Library (Application Support, " RB_PRODUCT "), so a new build keeps them.";
        }
        (play ?: show).keyEquivalent = @"\r";
        [self setPage:vstack(@[ label(@RB_PRODUCT " is ready", 20, YES),
                                label(@"The build is complete. It carries everything it needs: the disc image is no longer required to "
                                      @"play.", 13, NO), label(how, 13, NO), mono(out) ], 14)
              buttons:play ? @[ done, show, play ] : @[ done, show ]];
    } else {
        NSTextField *msg = label(g_cancel ? @"The build was cancelled." : [NSString stringWithFormat:@"Error: %@.", err], 13, NO);
        NSButton *back = [self button:@"Back" action:@selector(showDisc:)];
        back.keyEquivalent = @"\r";
        if (!g_cancel)
            msg.textColor = NSColor.systemRedColor;
        [self setPage:vstack(@[ label(g_cancel ? @"Cancelled" : @RB_PRODUCT " could not be built", 20, YES), msg,
                                label(@"Nothing was left behind in the folder.", 13, NO) ], 14)
              buttons:@[ [self button:@"Quit" action:@selector(terminate:)], back ]];
    }
}

- (void)reveal:(NSButton *)b { [NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:@[ [NSURL fileURLWithPath:b.identifier] ]]; }

- (void)play:(NSButton *)b
{
    [NSWorkspace.sharedWorkspace openApplicationAtURL:[NSURL fileURLWithPath:b.identifier]
                                        configuration:[NSWorkspaceOpenConfiguration configuration]
                                    completionHandler:nil];
}

- (void)terminate:(id)s { [NSApp terminate:nil]; }

@end

int main(int argc, char **argv)
{
    if (!rb_read_args(argc, argv, kTargets, 3, &g_args))
        return 2;
    if (g_args.build)
        return rb_run_args(&g_args);
    @autoreleasepool {
        NSApplication *app = [NSApplication sharedApplication];
        Builder *b = [Builder new];
        app.activationPolicy = getenv("RB_SNAPSHOT_QUIT") ? NSApplicationActivationPolicyProhibited : NSApplicationActivationPolicyRegular;
        app.delegate = b;
        [app run];
    }
    return 0;
}
