/* SwgOverlay.h: the movie over the race: its texts and the pause menu of the race's scene "Swg". */
#ifndef SEQUENCE_SWGOVERLAY_H
#define SEQUENCE_SWGOVERLAY_H

#include "sequence/MenuPause.h"

extern CPauseMenu g_swgOverlay;
extern bool g_swgOverlayRunning;
extern bool g_swgMessageTaken;          /* its answer was taken: the next step starts the movie again */

CPauseMenu *GetSwgOverlay(void);
void StartSwgOverlay(void);
/* A tick; the answer once the player has given one, else 0. */
int  StepSwgOverlay(void);
void StopSwgOverlay(void);

/* Makes the overlay (the original's static constructor); call it once before the main loop starts. */
void SwgOverlay_InitStatics(void);

#endif
