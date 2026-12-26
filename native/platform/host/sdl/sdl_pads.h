/* sdl_pads.h: game controllers through SDL 3's gamepad API, for the hosts that read them so:
 * host/linux (SDL is its whole host) and host/windows (SDL for the controllers alone). */
#ifndef RR_SDL_PADS_H
#define RR_SDL_PADS_H

#include "host/host.h"

/* SDL's gamepads up; own_thread: SDL reads them on a thread of its own (Windows: no SDL event loop
   runs there) */
int  sdl_pads_init(int own_thread);
void sdl_pads_quit(void);
/* host_pad_read, host_pad_kind and host_pad_rumble of these hosts */
int  sdl_pads_read(host_pad *p);
int  sdl_pads_kind(char *name, int n);
void sdl_pads_rumble(float heavy, float light);

#endif
