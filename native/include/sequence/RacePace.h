/* RacePace.h: the other cars of a race and the pace of the computer's cars. */
#ifndef SEQUENCE_RACEPACE_H
#define SEQUENCE_RACEPACE_H

#include "rr/rr_types.h"
#include "system/DataBase.h"            /* CDataBase, DbRow */

typedef struct CStartingGridManager CStartingGridManager;   /* race/StartingGrid.h */

/* The race's other cars: computer cars picked from the tables, or the players of a wireless race. */
typedef struct RaceCars {
    DbRow sequence;             /* the race they were made for */
    uint32_t seed;
    int32_t carClass;
    int32_t rivalCount;
    DbRow cars[13];
    int32_t colour565[13];      /* body colours, 0xRRGGBB; -1 the car's own */
    int32_t colour555[13];      /* light colours */
    int32_t nameIndex[13];      /* CarList.otherGridSlot */
    int32_t linkId[13];
    int32_t hostNameIndex;      /* the same of the player on this console */
    int32_t hostLinkId;
    char names[8][20];          /* the players of a wireless race, in the order of cars */
} RaceCars;
RR_SIZE32(RaceCars, 0x1f4);
RR_OFF32(RaceCars, cars, 0x14);
RR_OFF32(RaceCars, linkId, 0x118);
RR_OFF32(RaceCars, names, 0x154);

/* One object: the decomp calls it g_rivalCars and g_raceRivals. */
extern RaceCars g_rivalCars;

void RaceCars_Init(RaceCars *self);
void RaceCars_Clear(RaceCars *self);
/* Picks the computer cars of a race of the race table: at random among the best candidates of its
   class, not too many alike, in colours other than the player's own. */
void RaceCars_MakeFromTable(RaceCars *self, uint32_t seed, const DbRow *sequence, int bodyColour, int lightColour);
/* The players of the wireless session, in the starting grid's order. */
void RaceCars_MakeFromLink(RaceCars *self, const CStartingGridManager *grid);

/* The pace of the computer's cars, read from the race's package "Pace_<race>". */
typedef struct ComcarPace {
    CDataBase base;
    float behindRate;           /* behind the player: the rate, over which distances */
    float behindDistMin;
    float behindDistMax;
    float behindSlope;
    float forwardRate;          /* ahead of the player */
    float forwardDistMin;
    float forwardDistMax;
    float forwardSlope;
    /* Per computer car. The car controller (race/CarJobCtrl.c) also reads the last six of dashRate and
       of normalRate as two more sets of the values above: behind rate, nearest, farthest, ahead. */
    float dashTime[13];
    float dashRate[13];
    float normalRate[13];
    float easyPaceBase;
    float easyPaceRatio;
    float easyPaceOffset;
    int32_t bestCars[3];        /* the cars with the best normal rate */
} ComcarPace;
RR_SIZE32(ComcarPace, 0xfc);
RR_OFF32(ComcarPace, behindRate, 0x28);
RR_OFF32(ComcarPace, dashTime, 0x48);
RR_OFF32(ComcarPace, easyPaceBase, 0xe4);

extern ComcarPace g_comcarPace;

/* Asks for the pace package of the current race. */
void LoadPacePackage(void);
/* Opens the package's pace database into g_comcarPace. firstThree: the best cars are looked for
   among the first three cars only. */
void LoadComcarPace(int firstThree);
void ReadComcarPaceTables(ComcarPace *self, const void *data, int firstThree);
/* One of the *n indexes whose value is the smallest of vals (below 99999), at random; steps the
   seed of self. */
int  PickRandomLowest(RaceCars *self, const int32_t *vals, const int32_t *n);

/* Makes the other cars and the empty pace table (the original's static constructor); call it once before
   the main loop starts. */
void RacePace_InitStatics(void);

#endif
