/* RaceRandom.h: the race's random numbers, two angle helpers, and the rubber band. (RaceRandom.c,
 * RaceRandomInit.cpp.)
 */
#ifndef RACE_RACERANDOM_H
#define RACE_RACERANDOM_H

#include "race/RidgeComcar.h"
#include "race/RidgeMycar.h"
#include "rr/rr_types.h"

extern uint32_t g_random1Seed;
extern uint32_t g_random1State;
extern uint32_t g_random2State;

void SeedRandom1FromClock(void);
void RestartRandom1(void);              /* from its seed */
void SeedRandom2(uint32_t seed);
uint32_t Random1(void);                 /* 0 to 65535 */
uint32_t Random2(void);
float Random1Float(void);               /* 0 to 1 */
float Random2Float(void);
uint32_t RandomStep(uint32_t *state);
float RandomStepFloat(uint32_t *state);

float AngleDifference(float a, float b);        /* -pi to pi */
float FloatAbs(float x);

/* Sets the time scale of the player's car from how far it is behind the leader of the n others. */
void ApplyRubberBand(int n, CRidgeMycar *me, CRidgeComcar *cars);
/* The same for any car, at a strength of 0 (none) to 3, against one that has come as far as best: laps * g_fullTurn
   and the place on the course. */
void RubberBandCar(CRidgeCar *me, int strength, float best);

#endif
