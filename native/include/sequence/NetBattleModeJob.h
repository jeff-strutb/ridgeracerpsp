/* NetBattleModeJob.h: the network battle: races of up to four machines on the local network. It takes the place of the original's
 * mode for the PSP's wireless (CWirelessBattleModeJob), whose rules it keeps: the race of sequence number 3, a handicap,
 * the race going on behind the pause menu.
 *
 * The mode is a chain of steps: the main menu closes, its package stays or comes again, the screens run
 * (src/sequence/NetScreens.h) until the lobby's phase says that a race is to be loaded, the race runs, and its results are
 * shown before the lobby. The session itself is net/NetSession.h, the race's cars are race/NetSim.h. */
#ifndef SEQUENCE_NETBATTLEMODEJOB_H
#define SEQUENCE_NETBATTLEMODEJOB_H

#include "sequence/ModeJobScript.h"

typedef struct NetBattleModeJob {
    CModeJob base;              /* only its interface: there is no script */
    int32_t step;
    int32_t frames;             /* in the step */
    int32_t pauseHeld;          /* ticks that the pause button has been held */
    bool paused;                /* the choice to go on or leave lies over the race */
    bool leaving;               /* the player has chosen to leave the race */
} NetBattleModeJob;

extern NetBattleModeJob g_netBattleModeJob;     /* defined in system/GameModeJob.c */

void NetBattleModeJob_Init(NetBattleModeJob *self);

#endif
