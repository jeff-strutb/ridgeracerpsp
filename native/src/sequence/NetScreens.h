/* NetScreens.h: the screens of the network battle (sequence/NetBattleModeJob.h), in the look of the main menu and with its
 * pictures. */
#ifndef SEQUENCE_NETSCREENS_H
#define SEQUENCE_NETSCREENS_H

#include "net/NetSession.h"
#include "rr/rr_types.h"
#include "system/TextureManager.h"      /* TexPack */

/* What a step of them answers. */
enum { NET_SCREENS_OPEN, NET_SCREENS_LEAVE };           /* LEAVE: to the main menu */

/* How a player came out of a race, in the order of the places. */
enum { NET_CAME_HOME, NET_TIME_UP, NET_LEFT };
typedef struct NetResult {
    int how;
    int32_t time;               /* 3000 a second: the first one's own, the others' distance from it */
    bool me;
    uint8_t car, colour;
    char name[NET_NAME];
} NetResult;

/* The player as the lobby is to know it, kept from one visit to the next. */
extern NetPlayer g_netOwn;
extern int32_t g_netCourse, g_netClass, g_netCatchUp;   /* what a host chose last */

/* The car itself when it is of the class, else the one in the same place of that class. */
int  NetScreens_FitCar(int car, int carClass);

/* Before anything else: what is known of the cars and courses. */
void NetScreens_Setup(void);
/* With the main menu's pictures, on the first page, the lobby when there is one, or the results if count is not 0. */
void NetScreens_Open(const TexPack *pictures, const NetResult *result, int count, int course);
int  NetScreens_Step(void);
/* The car on show and the pictures go. Before another sequence is started. */
void NetScreens_Close(void);

/* Over the race: whether to go on. 0 while it is open, 1 go on, 2 the other choice: the host's is to quit the race, for
   everybody, a guest's to leave. */
void NetScreens_OpenPause(void);
int  NetScreens_StepPause(void);
/* The others are not to be heard. */
void NetScreens_DrawWaiting(void);

#endif
