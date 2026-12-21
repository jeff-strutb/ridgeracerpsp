/* Start menu methods placed after the menu screens' object file (retail 0x076e90 to
   0x076f98): two flag setters and a constant answer from the start menu's vtable, and the
   reset of the start menu's settings record before its table is loaded. */

/* The part of the start menu object these methods touch. */
struct StartMenu {
    char m0[520];
    bool loadingFinished;
    char m521[2];
    bool rallyXLoaded;
};

/* The start menu's settings record, cleared before the table is read into it. */
struct StartMenuSet {
    char tourRaces[48];
    char tourQualifyCP[48];
    char tourCarLevel[48];
    char tourCourse[48][10];
    char tourPrize[48];
    char tourPrizeType[48];
    char tourCount;
    char tourType[48];
    int tourSpare[48];
    int courseLength[26];
    int courseSpare[26];
    char courseClassTime[832];
    char courseCount;
    char carClass[60];
    char carMaker[60];
    char carGrade[60];
    char carDriftType[60];
    int carTextId[60];
    int carMaxSpeed[60];
    int carPrizeTour[60];
    char carCount;
};

/* @implements 0x076e90 us _ZN6Select10CStartMenu15LoadingFinishedEv
   WHAT IT DOES: Notes that the packages the title loads are in (virtual slot 17, called by the
   title job once the sequence is idle); Rally-X may then end. */
extern "C" void _ZN6Select10CStartMenu15LoadingFinishedEv(StartMenu *m)
{
    m->loadingFinished = 1;
}

/* @implements 0x076e9c us _ZN6Select10CStartMenu11GetSettingsEPNS_9CMenuDataEi
   WHAT IT DOES: Answers 0 (the start menu's reply to this vtable query). */
extern "C" int _ZN6Select10CStartMenu11GetSettingsEPNS_9CMenuDataEi(StartMenu *m)
{
    return 0;
}

/* @implements 0x076ea4 us _ZN6Select10CStartMenu12RallyXLoadedEv
   WHAT IT DOES: Notes that the Rally-X packages are in (virtual slot 18, called by the title job
   when the Rally-X music package answers); Rally-X may then start. */
extern "C" void _ZN6Select10CStartMenu12RallyXLoadedEv(StartMenu *m)
{
    m->rallyXLoaded = 1;
}

/* @implements 0x076eb0 us ClearStartMenuRecord
   WHAT IT DOES: Clears the start menu's settings record: the 48 entry tables (flags, names
   and values), the 26 entry tables and the 60 entry tables, and the three single flags. The
   26 entry loop clears one name byte per entry from inside an empty inner loop of 8. */
extern "C" void ClearStartMenuRecord(StartMenuSet *s)
{
    int i, j;

    for (i = 0; i < 48; i++) {
        s->tourSpare[i] = 0;
        s->tourRaces[i] = 0;
        s->tourQualifyCP[i] = 0;
        s->tourCarLevel[i] = 0;
        s->tourPrize[i] = 0;
        s->tourPrizeType[i] = 0;
        s->tourType[i] = 0;
        for (j = 0; j < 10; j++)
            s->tourCourse[i][j] = 0;
    }
    for (i = 0; i < 26; i++) {
        s->courseLength[i] = 0;
        s->courseSpare[i] = 0;
        for (j = 0; j < 8; j++)
            s->tourCourse[i][i] = 0;
    }
    for (i = 0; i < 60; i++) {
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
