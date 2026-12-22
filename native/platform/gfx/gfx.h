/* gfx.h: what start-up calls of the drawing layer; the game itself uses only rr/rr_gfx.h. */
#ifndef RR_PLATFORM_GFX_H
#define RR_PLATFORM_GFX_H

#include "rr/rr_gfx.h"

/* Starts the renderer on the host's window (host_window_handle), after host_window_open. 1 on
   success. gfx_submit does it by itself when it has not been done. */
int  gfx_open(void);
/* Frees everything the drawing layer and the renderer hold; before host_window_close. */
void gfx_close(void);

#endif
