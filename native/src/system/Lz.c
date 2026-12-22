/* What the sequence manager is to load next: its plain settings. */
#include "sequence/SequenceManager.h"

/* @from 0x0030c0
   Nothing reads the value by name. */
void CSequence_SetSequenceRequestValue1(CSequence *self, int v) { self->requestValue1 = v; }

/* @from 0x0030c8
   The sequence to run: the menus, the demo, the race ... */
void CSequence_SetSequenceNumber(CSequence *self, int v) { self->nextSequence = v; }

/* @from 0x0030d0
   The course the sequence will load. */
void CSequence_SetCourse(CSequence *self, DbRow row) { self->course = row; }

/* @from 0x0030ec */
void CSequence_SetSequenceRequestFlag(CSequence *self, uint8_t v) { self->requestFlag = v; }

/* @from 0x0030f4
   Forgets the other cars, those to load and those that are loaded. */
void CSequence_ClearRivals(CSequence *self)
{
    for (int i = 0; i < 15; i++) {
        self->rivals[i] = (DbRow){ NULL, 0 };
        self->rememberedRivals[i] = (DbRow){ NULL, 0 };
    }
}

/* @from 0x003150
   Another car: a row of the car table. */
void CSequence_SetRival(CSequence *self, int i, DbRow row) { self->rivals[i] = row; }

/* @from 0x00317c
   A player's car. */
void CSequence_SetPlayerCar(CSequence *self, int i, DbRow row) { self->playerCars[i] = row; }

/* @from 0x0031a8 */
void CSequence_SetSequenceRequestValue3(CSequence *self, int v) { self->requestValue3 = v; }

/* @from 0x0031b0 */
int CSequence_GetSequenceRequestValue1(CSequence *self) { return self->requestValue1; }

/* @from 0x0031b8 */
int CSequence_GetSequenceNumber(CSequence *self) { return self->nextSequence; }

/* @from 0x0031c0 */
DbRow CSequence_GetCourse(CSequence *self) { return self->course; }

/* @from 0x0031d4 */
uint8_t CSequence_GetSequenceRequestFlag(CSequence *self) { return self->requestFlag; }

/* @from 0x0031dc */
DbRow CSequence_GetRival(CSequence *self, int i) { return self->rivals[i]; }

/* @from 0x003200 */
DbRow CSequence_GetPlayerCar(CSequence *self, int i) { return self->playerCars[i]; }

/* @from 0x003224 */
int CSequence_GetSequenceRequestValue3(CSequence *self) { return self->requestValue3; }
