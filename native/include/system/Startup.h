/* Startup.h: the global objects of the game, which the original's static constructors made before main. */
#ifndef SYSTEM_STARTUP_H
#define SYSTEM_STARTUP_H

void InitStatics(void);                 /* once, before anything else of the game */
void FiniStatics(void);                 /* the other way: after the main loop job has ended */

#endif
