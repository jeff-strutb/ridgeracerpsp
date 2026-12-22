/* RallyXSetup.h: the way into the Rally-X game from the title: start, a frame, stop.
 *
 * The game keeps its own playfield shape in the middle of the window, as large as fits: its frame is
 * drawn at GFX_ANCHOR_CENTRE and clipped to the playfield, on a black window. */
#ifndef SEQUENCE_RALLYXSETUP_H
#define SEQUENCE_RALLYXSETUP_H

/* Its texture and mazes come from g_rallyXCommonPackage (system/MainLoopJob.h). */
void RallyXStart(int demo);
/* Steps the game by one tick of 1/60 s and records its drawing; returns 1 once a demo is over. */
int  RallyXFrame(void);
void RallyXStop(void);
int  RallyXRunning(void);

#endif
