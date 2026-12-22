/* The sound bank release call. */
#include "sound/NuSound.h"
#include "sound/SoundBank.h"

/* @from 0x10db1c
   Deletes the bank list. */
int NuSoundReleaseBanks(void)
{
    DeleteBankList();
    return 0;
}
