/* NetSim.h: the race of a network game, driven the same on every machine.
 *
 * Besides the cars that are shown there are the cars that count: one for each player, all of the kind the player
 * drives, in the players' order, stepped by the controls of net/NetSession.h and nothing else. As the same steps from
 * the same start give the same numbers on every machine, all see one race.
 *
 * Controls that have not arrived are guessed, and the race goes on without waiting. Each tick is remembered as it
 * began. When a guess turns out wrong the race goes back to that tick and drives again up to now, all within one
 * tick of the game. What that changes of a car's place is not shown at once: the car is drawn where it was and
 * goes over to where it is within a quarter of a second.
 *
 * The laps and the finish are part of that race, so that they are taken back with it too. sequence/InfoRaceNet.c makes the
 * race's display of them.
 */
#ifndef RACE_NETSIM_H
#define RACE_NETSIM_H

#include "race/RidgeMycar.h"
#include "rr/rr_types.h"

enum { SIM_CARS = 4, SIM_LAPS = 8, SIM_SECTORS = 3 };

/* What a car has done. Times are the race's clock: 3000 a second from the start, -1 not yet. */
typedef struct SimLaps {
    int32_t finish;             /* FINISH_* of sequence/InfoLaps.h */
    int32_t laps;               /* laps done; -1 before the line */
    int32_t sector;             /* where in the lap it is */
    int32_t line[SIM_LAPS + 1];                 /* over the line at the end of that many laps */
    int32_t sectors[SIM_LAPS][SIM_SECTORS];     /* over each sector's end */
    float distance;             /* how far it has come, in points of the course */
} SimLaps;

/* One of the race's cars. */
typedef struct SimCar {
    bool present;
    CRidgeCar *shown;           /* the car that is drawn, with its files loaded; its type stays its own */
    bool manual;
    float along, side;          /* its place on the grid */
} SimCar;

/* Makes the cars that count and puts them on the grid, and the shown ones to them. */
void NetSim_Begin(const SimCar car[SIM_CARS], int me, uint32_t seed, const char *course, int catchUp);
/* The rest of what the race needs, before its first tick: its clock (below 0 in the countdown), its laps, and the
   ends of the course's sectors. */
void NetSim_SetRace(int32_t clock, int laps, int sectorCount, const float *sectorEnd);
void NetSim_End(void);
bool NetSim_Running(void);              /* between the two */

/* A tick of the game: takes the player's controls, corrects what was guessed wrong, goes on to where the race is
   now, and moves the shown cars. Without go it only corrects. */
void NetSim_Step(uint32_t input, bool go);
/* The other machines have not been heard for so long that the race cannot go on without them. */
bool NetSim_Waiting(void);

/* The player's hands are at a menu that lies over the race: the car gets no controls. */
void NetSim_SetHandsOff(bool off);
bool NetSim_HandsOff(void);

int32_t NetSim_Clock(void);
const SimLaps *NetSim_Laps(int player);         /* as the race is now, guesses and all */
const SimLaps *NetSim_CertainLaps(int player);  /* what can not change any more */
bool NetSim_Present(int player);                /* still in the race */
int32_t NetSim_TimeLeft(void);                  /* for those not home yet: ten seconds once the first is */
/* Everybody is home, out of time or gone, and that is certain. */
bool NetSim_Over(void);
/* The players in the order they came in, by what is certain. Returns how many. */
int NetSim_Order(int order[SIM_CARS]);

/* What two machines have to agree on to drive the same race. */
uint32_t NetSim_Kind(void);

#endif
