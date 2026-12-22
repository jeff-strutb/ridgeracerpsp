/* args.c: the command line and the environment. */
#include <stdlib.h>

#include "os/os_int.h"

OsArgs os_args;

static void usage(FILE *f)
{
    fprintf(f, "ridgeracer [options]\n"
               "  --data FILE           the game's data, in place of rrdata.bin (RR_DATA)\n"
               "  --window WxH          size of the window's picture (RR_WINDOW)\n"
               "  --fullscreen          full screen; Alt+Enter and F11 switch (RR_FULLSCREEN=1)\n"
               "  --fov N               field of view, 1 the original's, 1.5 half as wide again (RR_FOV)\n"
               "  --frames N            leave after N frames (RR_FRAMES)\n"
               "  --screenshot N FILE   write frame N as a PNG file and leave (RR_SCREENSHOT=\"N FILE\");\n"
               "                        with --frames, go on until then\n"
               "  --fast                do not wait: every frame counts as one sixtieth (RR_FAST=1)\n"
               "  --headless            no window and no sound (RR_HEADLESS=1)\n"
               "  --nopause             play on when the window loses the focus (RR_NOPAUSE=1)\n"
               "In the game: Escape, F1 or both sticks pressed in open the pause menu, where the controls are.\n"
               "Also: RR_SAVEDIR, RR_LANG (en, fr, es, de, it), RR_NICKNAME, RR_VSYNC=0, RR_NETPORT,\n"
               "      RR_NETLAG=\"60 10 2\" (a slow network: milliseconds, how much they vary, percent lost),\n"
               "      RR_PRESS=\"120:START 300-420:CROSS+RIGHT\" (buttons at those frames; also MENU,\n"
               "      KEY.Space, PAD.LB, MOUSE@0.5,0.5), RR_WAV=FILE (the sound,\n"
               "      in place of the speakers), RR_STATS=1 (how evenly the pictures came).\n");
}

static int flag(const char *name)
{
    const char *e = getenv(name);
    return e && e[0] && !(e[0] == '0' && !e[1]);
}

static int size_arg(const char *s)
{
    int w = 0, h = 0;
    if (sscanf(s, "%dx%d", &w, &h) != 2 || w < 16 || h < 16 || w > 16384 || h > 16384)
        return 0;
    os_args.win_w = w;
    os_args.win_h = h;
    return 1;
}

int os_args_parse(int argc, char **argv, int *status)
{
    const char *e;
    int i, bad = 0;

    memset(&os_args, 0, sizeof os_args);
    if ((e = getenv("RR_FRAMES")) != NULL)
        os_args.frames = atoi(e);
    if ((e = getenv("RR_SCREENSHOT")) != NULL && sscanf(e, "%d %1023[^\n]", &os_args.shot_frame, os_args.shot_file) != 2)
        os_args.shot_frame = 0;
    if ((e = getenv("RR_WINDOW")) != NULL)
        size_arg(e);
    if ((e = getenv("RR_DATA")) != NULL)
        snprintf(os_args.data, sizeof os_args.data, "%s", e);
    if ((e = getenv("RR_FOV")) != NULL && atof(e) > 0)
        os_args.fov = (float)atof(e);
    os_args.fullscreen = flag("RR_FULLSCREEN");
    os_args.fast = flag("RR_FAST");
    os_args.headless = flag("RR_HEADLESS");
    os_args.nopause = flag("RR_NOPAUSE");
    os_args.novsync = getenv("RR_VSYNC") && !flag("RR_VSYNC");

    for (i = 1; i < argc && !bad; i++) {
        const char *a = argv[i];
        int left = argc - i - 1;
        if (!strcmp(a, "--help") || !strcmp(a, "-h")) {
            usage(stdout);
            *status = 0;
            return 0;
        } else if (!strcmp(a, "--frames") && left >= 1) {
            os_args.frames = atoi(argv[++i]);
            bad = os_args.frames <= 0;
        } else if (!strcmp(a, "--screenshot") && left >= 2) {
            os_args.shot_frame = atoi(argv[++i]);
            snprintf(os_args.shot_file, sizeof os_args.shot_file, "%s", argv[++i]);
            bad = os_args.shot_frame <= 0;
        } else if (!strcmp(a, "--window") && left >= 1) {
            bad = !size_arg(argv[++i]);
        } else if (!strcmp(a, "--fov") && left >= 1) {
            os_args.fov = (float)atof(argv[++i]);
            bad = !(os_args.fov > 0);
        } else if (!strcmp(a, "--data") && left >= 1) {
            snprintf(os_args.data, sizeof os_args.data, "%s", argv[++i]);
        } else if (!strcmp(a, "--fullscreen")) {
            os_args.fullscreen = 1;
        } else if (!strcmp(a, "--fast")) {
            os_args.fast = 1;
        } else if (!strcmp(a, "--headless")) {
            os_args.headless = 1;
        } else if (!strcmp(a, "--nopause")) {
            os_args.nopause = 1;
        } else if (strncmp(a, "-psn_", 5) != 0 && strncmp(a, "-NS", 3) != 0) {      /* (the Finder's own) */
            bad = 1;
        }
    }
    if (bad) {
        fprintf(stderr, "ridgeracer: wrong argument \"%s\"\n", argv[i - 1]);
        usage(stderr);
        *status = 2;
        return 0;
    }
    return 1;
}
