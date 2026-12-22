/* BackToTitle.h: from anywhere in the game back to its title, as the pause menu offers. */
#ifndef SYSTEM_BACKTOTITLE_H
#define SYSTEM_BACKTOTITLE_H

/* Each tick, once the pad is read: tells the platform whether the title is on, and goes there once it is asked to and
   nothing is loading. */
void BackToTitle_Step(void);

#endif
