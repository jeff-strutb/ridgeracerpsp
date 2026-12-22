/* The sound bank calls of the sound library: loading a bank into the bank list and asking for its
   state. The bank list itself is in SoundBank.c. */
#include "sound/NuSound.h"
#include "sound/SoundBank.h"

/* @from 0x10d334
   Loads a bank (its header, its samples and the slot id it gets back): the load's own result, or
   an error when no id pointer was given. */
int NuSoundLoadBank(struct BankHeader *h, const struct BankData *data, uint16_t *id)
{
    int r = NUSOUND_ERROR;

    if (id)
        r = LoadBank(h, data, id);
    return r;
}

/* @from 0x10d360
   Releases the most recently loaded bank. */
int NuSoundReleaseLastBank(void)
{
    return ReleaseLastBank();
}

/* @from 0x10d37c
   Reads the status of a bank slot into *status: 3 when a bank is loaded there, else 0. */
int NuSoundGetBankStatus(uint16_t bank, uint16_t *status)
{
    if (bank >= BANK_SLOTS)
        return NUSOUND_BANK_NUMBER;
    if (!status)
        return NUSOUND_NO_STATUS_POINTER;
    if (IsBankSlotFree(bank))
        *status = 0;
    else
        *status = 3;
    return 0;
}

/* @from 0x10d3e0
   Stops every voice and releases every bank. */
int NuSoundFreeBanks(void)
{
    nuSoundKeyAllOff();
    ReleaseAllBanks();
    return 0;
}

/* @from 0x10d408
   Would look bank h's id up; the bank list leaves *id as it is. */
int GetBankIdByHandle(uint16_t bank, int32_t *id)
{
    if (bank >= BANK_SLOTS)
        return NUSOUND_BANK_NUMBER;
    if (!id)
        return NUSOUND_NO_ID_POINTER;
    BankListSetNothing(bank, id);
    return 0;
}
