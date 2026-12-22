/* MenuSound.c: the sounds the menus' movies ask for by number. */
#include <stdlib.h>

#include "sequence/MenuBase.h"
#include "sound/MenuVoice.h"
#include "sound/RaceVoice.h"

/* A sound's number, the player of effects that has it, and its event there. In the order of the numbers. */
typedef struct MenuSound {
    int32_t number;
    uint8_t player, event;
} MenuSound;
enum { MENU, RACE };
static const MenuSound s_sounds[] = {
    { 100001001, RACE, 3 }, { 100001002, RACE, 4 }, { 100001003, RACE, 5 }, { 100001004, RACE, 6 },
    { 100001005, RACE, 7 }, { 100001006, RACE, 8 }, { 100001007, RACE, 11 }, { 100001008, MENU, 6 },
    { 100001009, MENU, 9 }, { 100001011, MENU, 2 }, { 100001014, MENU, 23 }, { 110001001, MENU, 24 },
    { 110001002, MENU, 25 }, { 130001001, RACE, 33 }, { 130001002, RACE, 34 }, { 130001003, RACE, 28 },
    { 130001004, RACE, 27 }, { 130001005, RACE, 29 }, { 130001006, RACE, 30 }, { 130001007, RACE, 31 },
    { 130001008, RACE, 32 }, { 130001009, RACE, 35 }, { 130001010, RACE, 36 }, { 130001011, RACE, 25 },
    { 130001012, RACE, 26 }, { 130001013, RACE, 45 }, { 130001014, RACE, 46 }, { 130001015, RACE, 40 },
    { 130001016, RACE, 39 }, { 130001017, RACE, 41 }, { 130001018, RACE, 42 }, { 130001019, RACE, 43 },
    { 130001020, RACE, 44 }, { 130001021, RACE, 47 }, { 130001022, RACE, 48 }, { 130001023, RACE, 37 },
    { 130001024, RACE, 38 }, { 140001001, RACE, 49 }, { 140001002, RACE, 50 }, { 140001003, RACE, 51 },
    { 140001004, RACE, 52 }, { 140001005, RACE, 53 }, { 140001006, RACE, 54 }, { 140001007, RACE, 55 },
    { 140001008, RACE, 56 }, { 140001009, RACE, 57 }, { 140001010, RACE, 58 }, { 140001011, RACE, 59 },
    { 140001012, RACE, 60 }, { 140001013, RACE, 61 }, { 140001014, RACE, 62 }, { 140001015, RACE, 63 },
    { 140001016, RACE, 64 }, { 140001017, RACE, 65 }, { 140001018, RACE, 66 }, { 140001019, RACE, 67 },
    { 140001020, RACE, 68 }, { 140001021, RACE, 69 }, { 140001022, RACE, 70 }, { 200001001, RACE, 1 },
    { 200001002, RACE, 1 }, { 200001006, RACE, 0 }, { 200001009, RACE, 0 }, { 200001010, MENU, 0 },
    { 200001011, MENU, 0 }, { 200001012, MENU, 0 }, { 200001013, MENU, 22 }, { 200001014, MENU, 23 },
    { 200003001, MENU, 4 }, { 200006001, MENU, 10 }, { 200006002, RACE, 72 }, { 200006003, MENU, 12 },
    { 200007001, RACE, 9 }, { 200007002, MENU, 13 }, { 200100001, MENU, 34 }, { 300001001, RACE, 23 },
    { 300001002, MENU, 9 }, { 300001003, RACE, 21 }, { 300001004, MENU, 5 }, { 300001100, MENU, 4 },
    { 300002001, RACE, 71 }, { 300003001, RACE, 24 }, { 300005001, RACE, 15 }, { 300005002, RACE, 16 },
    { 400003001, RACE, 12 }, { 400003002, MENU, 26 }, { 400012001, RACE, 13 }, { 400012005, RACE, 14 },
    { 500001001, RACE, 22 }, { 600001001, MENU, 20 }, { 600002001, MENU, 17 }, { 600004001, MENU, 19 },
    { 600005001, MENU, 27 }, { 600006004, MENU, 28 }, { 600009001, MENU, 29 }, { 600011001, MENU, 30 },
    { 600011002, MENU, 31 }, { 600012001, MENU, 32 }, { 600015001, MENU, 33 }, { 800004001, RACE, 10 },
    { 800004002, MENU, 14 },
};

/* @from 0x06b7b4
   A number that is not in the list gives the sound of the cursor. */
int PlayMenuMovieSound(const char *name)
{
    int number = atoi(name + 5), lo = 0, hi = RR_COUNT(s_sounds) - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        const MenuSound *s = &s_sounds[mid];
        if (s->number == number) {
            if (s->player == RACE)
                CRaceVoice_PlayEvent(CRaceVoice_Get(), s->event);
            else
                CMenuVoice_PlayEvent(CMenuVoice_Get(), s->event);
            return 0;
        }
        if (s->number < number)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    CMenuVoice_PlayEvent(CMenuVoice_Get(), 1);
    return 0;
}
