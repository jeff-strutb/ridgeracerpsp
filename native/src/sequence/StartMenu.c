/* StartMenu.c: what the title job tells the start menu, and the record of tours, courses and cars
   before it is filled. */
#include "sequence/StartMenu.h"

/* @from 0x076e90 */
void CStartMenu_LoadingFinished(CStartMenu *self)
{
    self->packagesLoaded = true;
}

/* @from 0x076e9c */
int CStartMenu_GetSettings(CStartMenu *self, CMenuData *data, int kind)
{
    (void)self;
    (void)data;
    (void)kind;
    return 0;
}

/* @from 0x076ea4 */
void CStartMenu_RallyXLoaded(CStartMenu *self)
{
    self->miniGameLoaded = true;
}

/* @from 0x076eb0
   The class times of the courses stay: the original's loop over them clears a course of the tours'
   table instead, which is empty by then. The courses' row names and the lowest QualifyCPs stay too;
   LoadStartMenuRecord sets them all. */
void ClearStartMenuRecord(StartMenuRecord *s)
{
    for (int i = 0; i < 48; i++) {
        s->tourSpare[i] = 0;
        s->tourRaces[i] = 0;
        s->tourQualifyCP[i] = 0;
        s->tourCarLevel[i] = 0;
        s->tourPrize[i] = 0;
        s->tourPrizeType[i] = 0;
        s->tourType[i] = 0;
        for (int j = 0; j < 10; j++)
            s->tourCourse[i][j] = 0;
    }
    for (int i = 0; i < 26; i++) {
        s->courseLength[i] = 0;
        s->courseSpare[i] = 0;
    }
    for (int i = 0; i < 60; i++) {
        s->carClass[i] = 0;
        s->carMaker[i] = 0;
        s->carGrade[i] = 0;
        s->carDriftType[i] = 0;
        s->carMaxSpeed[i] = 0;
        s->carPrizeTour[i] = 0;
        s->carTextId[i] = 0;
    }
    s->tourCount = 0;
    s->courseCount = 0;
    s->carCount = 0;
}
