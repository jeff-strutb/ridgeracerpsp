/* main.c: the program's start and end around the game's own main. */
#include <stdlib.h>

#include "gfx/gfx.h"
#include "host/host.h"
#include "os/os_int.h"
#include "render/rdr.h"
#include "rr/rr_audio.h"
#include "rr/rr_pack.h"

#define TITLE "Ridge Racer"

static int s_shut;

void os_shutdown(void)
{
    if (s_shut)
        return;
    s_shut = 1;
    os_stats_print();
    os_rumble_stop();
    os_view_save();
    os_net_close();
    aud_shutdown();
    gfx_close();
    rr_pack_close();
    host_window_close();
    host_shutdown();
}

static int s_ticks;                     /* pictures the game has drawn */

/* A file name with a % in it (shot%05d.png) asks for a picture every shot_frame ticks, not just one. */
static int shot_at(int tick)
{
    if (!os_args.shot_frame)
        return 0;
    return strchr(os_args.shot_file, '%') ? tick % os_args.shot_frame == 0 : tick == os_args.shot_frame;
}

int os_shot_due(void) { return shot_at(s_ticks + 1); }

void os_after_tick(void)
{
    s_ticks++;
    if (shot_at(s_ticks)) {
        const char *number = strchr(os_args.shot_file, '%');
        char file[1024];
        int w = 0, h = 0;
        uint32_t *px = rdr_read_frame(&w, &h);
        if (number)
            snprintf(file, sizeof file, "%.*s%05d%s", (int)(number - os_args.shot_file), os_args.shot_file, s_ticks,
                     number + strcspn(number, "d") + (strchr(number, 'd') != NULL));
        else
            snprintf(file, sizeof file, "%s", os_args.shot_file);
        if (!px || !os_png_write(file, px, w, h))
            fprintf(stderr, "ridgeracer: no picture written to %s\n", file);
        free(px);
        if (!os_args.frames && !number)
            os_request_quit();
    }
    if (os_args.frames && s_ticks >= os_args.frames)
        os_request_quit();
}

int os_main(int argc, char **argv)
{
    char msg[1600];
    int status = 0, w, h;

    if (!os_args_parse(argc, argv, &status))
        return status;
    host_set_app_name(TITLE, TITLE);
    host_init(argc, argv);

    if (!rr_pack_open(os_args.data[0] ? os_args.data : NULL)) {
        snprintf(msg, sizeof msg, "The game's data cannot be opened.\n\n%s\n\nrrdata.bin is made from your own disc by "
                 "native/build.sh and belongs beside the program.", rr_pack_error());
        if (os_args.headless)
            fprintf(stderr, "ridgeracer: %s\n", msg);
        else
            host_message_box(msg, TITLE);
        host_shutdown();
        return 1;
    }

    os_input_init();
    os_view_init();
    if (!os_args.headless) {
        w = os_args.win_w ? os_args.win_w : 1280;
        h = os_args.win_h ? os_args.win_h : 720;
        if (!host_window_open(w, h, os_view_fullscreen(), TITLE)) {
            host_message_box("The window cannot be opened.", TITLE);
            rr_pack_close();
            host_shutdown();
            return 1;
        }
        os_events(0);
    }
    os_view_update();
    if (!gfx_open()) {
        if (os_args.headless)
            fprintf(stderr, "ridgeracer: the renderer cannot start\n");
        else
            host_message_box("The graphics device cannot be used.", TITLE);
        os_shutdown();
        return 1;
    }
    rdr_set_vsync(!os_args.novsync && !os_args.fast);
    host_audio_enable(!os_args.headless && !os_args.fast);
    aud_init();
    host_thread_interactive();
    os_time_init();

    status = rr_main();

    os_shutdown();
    return status;
}

#if !HOST_MOBILE                       /* there the host calls os_main */
int main(int argc, char **argv) { return os_main(argc, argv); }
#endif
