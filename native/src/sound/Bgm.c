/* The music of races, replays and the music player: one stream over the pack of 30 tunes. It turns the
   menus' music numbers into a tune, picks at random within a group or over all, and pauses by
   keeping the cursor and starting again from it. */
#include <stdlib.h>

#include "sequence/RacePace.h"
#include "sequence/SequenceManager.h"
#include "sound/Bgm.h"
#include "sound/SoundMath.h"
#include "sound/StreamChannels.h"

CBgm g_bgm;
const CStreamBaseVtbl CBgm_vtbl = {(void (*)(CStreamBase *))CBgm_Fini, (void (*)(CStreamBase *))CBgm_Delete};

/* @from 0x0961e0 0x096234
   Makes the music stream with no track. */
void CBgm_InitObject(CBgm *self)
{
    CStreamBase_Init(&self->base);
    self->base.vt = &CBgm_vtbl;
    CBgm_ClearTrack(self);
}

/* @from 0x096288 0x0962bc
   Forgets the stream's channel and data. */
void CBgm_Fini(CBgm *self)
{
    self->base.channel = -1;
    self->base.dataId = 0;
    CStreamBase_Fini(&self->base);
}

/* @from 0x0962f0 */
void CBgm_Delete(CBgm *self)
{
    CBgm_Fini(self);
    free(self);
}

/* @from 0x096334
   Clears the track and sets the stream up on channel 0 and pack 0. */
void CBgm_Init(CBgm *self)
{
    CBgm_ClearTrack(self);
    CStreamBase_Setup(&self->base, 0, 0);
}

/* @from 0x096368
   Takes the course's music number from the course database (when there is a
   course) and clears the pause and the retry. */
void CBgm_SetupCourse(CBgm *self, DbRow course)
{
    if (course.name)
        self->courseMenuNo = *(uint8_t *)CDataBase_Get(&g_courseDataBase, "Bgm", course.name, 0, 0);
    self->retryResume = 0;
    self->paused = 0;
}

/* @from 0x096408
   Clears the track and stops the stream. */
void CBgm_StopAndClear(CBgm *self)
{
    CBgm_ClearTrack(self);
    CStreamBase_Stop(&self->base);
}

/* @from 0x096434
   Selects the race's music from the menu number (-1: the course's) and starts
   it, unless the disc is out (then the kept cursor is cleared). Returns the start's result,
   or -1. */
int CBgm_StartGame(CBgm *self, int menu)
{
    int disc = IsDiscOut();
    if (CBgm_SelectNo(self, menu) < 0)
        return -1;
    if (disc == 1) {
        self->savedCursor = 0;
        return -1;
    }
    self->retryResume = 0;
    self->discOut = 0;
    return CStreamBase_Start(&self->base, self->trackNo);
}

/* @from 0x0964c4
   Selects the music player's music from the menu number and starts it, unless
   the disc is out. Returns the start's result, or -1. */
int CBgm_StartAvPlayer(CBgm *self, int menu)
{
    int disc = IsDiscOut();
    if (CBgm_SelectNo(self, menu) < 0)
        return -1;
    if (disc == 1)
        return -1;
    self->retryResume = 0;
    self->discOut = 0;
    return CStreamBase_Start(&self->base, self->trackNo);
}

/* @from 0x09654c
   Starts the selected music again for the replay, unless the disc is out (then
   the kept cursor is cleared). Returns the start's result, or -1. */
int CBgm_StartReplay(CBgm *self)
{
    if (IsDiscOut() == 1) {
        self->savedCursor = 0;
        return -1;
    }
    self->retryResume = 0;
    self->discOut = 0;
    return CStreamBase_Start(&self->base, self->trackNo);
}

/* @from 0x0965b4
   Fades the race's music out over a second and a half. */
int CBgm_FadeOutGame(CBgm *self)
{
    return CStreamBase_FadeOut(&self->base, 1500);
}

/* @from 0x0965ec
   Clears the track and fades the replay's music out over a second and a half. */
int CBgm_FadeOutReplay(CBgm *self)
{
    CBgm_ClearTrack(self);
    return CStreamBase_FadeOut(&self->base, 1500);
}

/* @from 0x09662c
   Returns the group of the current track. */
int CBgm_GetTrackGroup(CBgm *self)
{
    return CBgm_MenuNumberToGroup(self, self->trackNo + 1);
}

/* @from 0x09664c
   Returns the current track's place in its group. */
int CBgm_GetTrackPlaceInGroup(CBgm *self)
{
    return CBgm_MenuNumberToPlaceInGroup(self, self->trackNo + 1);
}

/* @from 0x09666c
   Returns the group (1 to 5) of a menu number: tracks 1-6, 7-12, 13-18, 19-24
   and 25-30, or the random pick 31 to 35 of each group; 6 for the random pick of all (255),
   7 for no music (0), -1 otherwise. */
int CBgm_MenuNumberToGroup(CBgm *self, int n)
{
    switch (n) {
    case 0:
        return 7;
    case 31:
        return 1;
    case 32:
        return 2;
    case 33:
        return 3;
    case 34:
        return 4;
    case 35:
        return 5;
    case 255:
        return 6;
    }
    if (n >= 1 && n < 7)
        return 1;
    if (n >= 7 && n < 13)
        return 2;
    if (n >= 13 && n < 19)
        return 3;
    if (n >= 19 && n < 25)
        return 4;
    return (n >= 25 && n < 31) ? 5 : -1;
}

/* @from 0x096728
   Returns a menu number's place in its group (0 to 5), 6 for a random pick, or
   -1. */
int CBgm_MenuNumberToPlaceInGroup(CBgm *self, int n)
{
    if (n >= 31 && n < 36)
        return 6;
    int g = CBgm_MenuNumberToGroup(self, n);
    if (g < 0)
        return -1;
    int first;
    switch (g) {
    case 1:
        first = 1;
        break;
    case 2:
        first = 7;
        break;
    case 3:
        first = 13;
        break;
    case 4:
        first = 19;
        break;
    case 5:
        first = 25;
        break;
    default:
        return -1;
    }
    return n - first;
}

/* @from 0x0967c4
   Says whether the current race plays the Pac-Man music: race type 5 with the
   first computer car's "BgmPackman" flag set. */
int CBgm_IsPackman(CBgm *self)
{
    if (*(uint8_t *)CDataBase_Get(&g_raceDataBase, "SequenceNumber", g_sequence.race.name, 0, 0) != 5)
        return 0;
    if (g_rivalCars.rivalCount <= 0)
        return 0;
    return *(uint8_t *)CDataBase_Get(&g_carDataBase, "BgmPackman", CSequence_GetRival(&g_sequence, 0).name, 0, 0) != 0;
}

/* @from 0x0968e0
   Pauses the music (the stream itself only while the disc is in). Returns 0. */
int CBgm_PauseMusic(CBgm *self)
{
    self->paused = 1;
    if (!self->discOut)
        CBgm_SaveCursorAndStop(self);
    return 0;
}

/* @from 0x096918
   Resumes the music (the stream itself only while the disc is in). Returns 0. */
int CBgm_ResumeMusic(CBgm *self)
{
    self->paused = 0;
    if (!self->discOut)
        CBgm_ResumeFromCursor(self);
    return 0;
}

/* @from 0x09694c
   Retries a failed resume. Returns 0, or -1 when it fails again. */
int CBgm_RetryPauseOff(CBgm *self)
{
    if (self->retryResume != 1)
        return 0;
    if (CStreamBase_RestartAt(&self->base, self->savedCursor) < 0)
        return -1;
    self->retryResume = 0;
    return 0;
}

/* @from 0x0969ac
   Watches the disc: pauses the music when it goes out, and when it is back
   restarts the track (no kept cursor) or resumes it, unless the music is paused. Returns 0. */
int CBgm_CheckDisc(CBgm *self)
{
    int disc = IsDiscOut();
    if (!self->discOut) {
        if (disc == 1) {
            self->discOut = disc;
            if (!self->paused)
                CBgm_SaveCursorAndStop(self);
        }
    } else if (disc == 0) {
        self->discOut = 0;
        if (!self->paused) {
            if (self->savedCursor == 0 && self->trackNo >= 0)
                CStreamBase_Start(&self->base, self->trackNo);
            else
                CBgm_ResumeFromCursor(self);
        }
    }
    return 0;
}

/* @from 0x096a6c
   Keeps the play cursor and stops the stream. Returns 0, or -1 with no track. */
int CBgm_SaveCursorAndStop(CBgm *self)
{
    if (self->trackNo < 0)
        return -1;
    self->savedCursor = CStreamBase_GetCursor(&self->base);
    CStreamBase_Stop(&self->base);
    return 0;
}

/* @from 0x096ab4
   Plays the stream again from the kept cursor, marking a failure for a retry.
   Returns 0, or -1. */
int CBgm_ResumeFromCursor(CBgm *self)
{
    if (self->trackNo < 0)
        return -1;
    if (CStreamBase_RestartAt(&self->base, self->savedCursor) < 0) {
        self->retryResume = 1;
        return -1;
    }
    return 0;
}

/* @from 0x096b04
   Turns a menu number (-1: the course's) into a track: 0 is no music, 31 to 35
   a random track of a group, 255 a random track of all 30, else the numbered track. Returns
   0, or -1 for no music. */
int CBgm_SelectNo(CBgm *self, int menu)
{
    if (menu < 0)
        self->menuNo = self->courseMenuNo;
    else
        self->menuNo = menu;
    int r;
    switch (self->menuNo) {
    case 0:
        self->trackNo = -1;
        break;
    case 31:
        r = SoundRandom() % 6;
        self->trackNo = r + 1;
        break;
    case 32:
        r = SoundRandom() % 6;
        self->trackNo = r + 7;
        break;
    case 33:
        r = SoundRandom() % 6;
        self->trackNo = r + 13;
        break;
    case 34:
        r = SoundRandom() % 6;
        self->trackNo = r + 19;
        break;
    case 35:
        r = SoundRandom() % 6;
        self->trackNo = r + 25;
        break;
    case 255:
        r = SoundRandom() % 30;
        self->trackNo = r + 1;
        break;
    default:
        self->trackNo = self->menuNo;
        break;
    }
    if (self->trackNo > 0)
        self->trackNo--;
    if (self->trackNo < 0)
        return -1;
    return 0;
}

/* @from 0x096d38
   Clears the track, the menu numbers, the kept cursor, the pause and the disc
   state. */
void CBgm_ClearTrack(CBgm *self)
{
    self->menuNo = -1;
    self->trackNo = -1;
    self->courseMenuNo = -1;
    self->retryResume = 0;
    self->savedCursor = -1;
    self->discOut = 0;
    self->paused = 0;
}

