/* The sound system as the game sees it: starting the library, the stack of banks loaded, the step of a
   frame, and the eight volumes the options scale. And the making of the sound code's global objects. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rr/rr_pack.h"
#include "sound/AvPlayerManager.h"
#include "sound/Bgm.h"
#include "sound/DjEvent.h"
#include "sound/DjSound.h"
#include "sound/Environ.h"
#include "sound/MenuBgm.h"
#include "sound/MenuVoice.h"
#include "sound/RaceVoice.h"
#include "sound/RadioInterface.h"
#include "sound/SeBank.h"
#include "sound/SePlayer.h"
#include "sound/Sound.h"
#include "sound/Sound3D.h"
#include "sound/SoundBus.h"
#include "sound/StreamChannels.h"
#include "sound/StreamManager.h"
#include "system/FileIo.h"

CSound g_sound;
int32_t g_soundUpdateTick;
int32_t g_soundExtraMs;

/* Makes the global objects of the sound code, in place of the start-up functions of its files. */
void Sound_InitStatics(void)
{
    CDjSound_Init(&g_menuDj);
    CRaceVoice_Init(&g_raceVoice);
    CSeBank_InitObject(&g_seBank);
    CDjEvent_Init(&g_djEvent);
    CStreamManager_Init(&g_streamManager);
    CBgm_InitObject(&g_bgm);
    CEnviron_Init(&g_environ);
    CMenuBgm_Init(&g_menuBgm);
    CDataBase_Init(&g_menuBgmDataBase);
    CAvPlayerManager_Init(&g_avPlayer);
    CSePlayer_InitObject(&g_sePlayer);
    CRadioInterface_Init(&g_radioInterface);
}

/* The library cannot start without a good configuration. */
static void CheckStart(int r)
{
    if (r) {
        fprintf(stderr, "sound: the mixer's configuration is not usable (%x)\n", (unsigned)r);
        exit(1);
    }
}

/* @from 0x01c2cc
   Starts the library with a configuration, or with the one in the disc's folder when none is given,
   sets up the streams, the 3D sounds and the output, empties the stack of banks and keeps the
   mixer's eight volumes. */
void CSound_Start(CSound *self, const char *config)
{
    if (config) {
        CheckStart(StartNuSound(0x4b0000, config));
    } else {
        char *text = CSound_ReadFile(self, "Sound/nus_config_ps2.txt");

        CheckStart(StartNuSound(0x4b0000, text));
        free(text);
    }
    InitDiscStreams(1);
    SetStreamBuffers(0, 0x20000, 0x4000, 1);
    SetStreamLoopCallback(NULL, 0);
    InitAtracChannels(0, 0);
    CreateSound3D();
    Sound3DSetDopplerScale(1.0f);
    NuSoundSetOutputMode(1);
    self->count = -10;
    self->top = -1;
    self->volume[0] = GetBusVolume(28);
    self->volume[1] = GetBusVolume(29);
    self->volume[2] = GetBusVolume(30);
    self->volume[3] = GetBusVolume(0);
    self->volume[4] = GetBusVolume(10);
    self->volume[5] = GetBusVolume(11);
    self->volume[6] = GetBusVolume(14);
    self->volume[7] = GetBusVolume(15);
    SetBusPanVolume(1, 64, 0.8f);
}

/* @from 0x01c458
   Pushes a bank, as a 3D bank when asked. On success it is kept on the stack under the slot the
   library gave it, which out gets too; otherwise returns the error. */
int CSound_PushBank(CSound *self, BankHeader *hd, const BankData *bd, int is3d, uint16_t *out)
{
    uint16_t id;
    int r = is3d == 1 ? Sound3DLoadBank(hd, bd, &id) : NuSoundLoadBank(hd, bd, &id);

    if (r != 0)
        return r;
    self->state[id] = 1;
    self->hd[id] = hd;
    self->bd[id] = bd;
    self->top = id;
    self->count = id;
    if (out)
        *out = id;
    return 0;
}

/* @from 0x01c578
   Pops the bank pushed last, if any, and marks its slot free. */
void CSound_PopBank(CSound *self)
{
    if (self->top >= 0) {
        NuSoundReleaseLastBank();
        self->state[self->top--] = 0;
    }
}

/* @from 0x01c5dc
   Pops every bank. */
void CSound_PopAllBanks(CSound *self)
{
    while (self->top >= 0)
        CSound_PopBank(self);
}

/* @from 0x01c618
   Clears a sound handle. */
void CSound_ClearBankInfo(CSound *self, SoundReq *info)
{
    memset(info, 0, sizeof *info);
}

/* @from 0x01c648
   Once a frame: moves the sound on by a sixtieth of a second, in whole milliseconds (16, 17, 17),
   then marks the banks that have become ready. */
void CSound_Update(CSound *self)
{
    int ms = g_soundExtraMs + (g_soundUpdateTick++ % 3 == 0 ? 16 : 17);
    int i, done = 0;

    Sound3DStep(ms);
    StepNuSound(ms);
    g_soundExtraMs = 0;
    for (i = 0; i <= self->count; i++) {
        if (self->state[i] == 1) {
            uint16_t status;

            NuSoundGetBankStatus((uint16_t)i, &status);
            if (status == 3) {
                done++;
                self->state[i] = 4;
            }
        } else {
            done++;
        }
    }
    if (done == self->count + 1)
        self->count = -10;
}

/* @from 0x01c7a4
   Sets one of the eight volumes to a percentage of the mixer's own. */
void CSound_SetVolumePercent(CSound *self, int which, int percent)
{
    float f = (float)percent / 100.0f;

    switch (which) {
    case VOLUME_EFFECTS:
        SetBusVolume(28, self->volume[0] * f);
        break;
    case VOLUME_MUSIC:
        SetBusVolume(30, self->volume[2] * f);
        break;
    case VOLUME_VOICE:
        SetBusVolume(29, self->volume[1] * f);
        break;
    case VOLUME_MASTER:
        SetBusVolume(0, self->volume[3] * f);
        break;
    case VOLUME_BUS_10:
        SetBusVolume(10, self->volume[4] * f);
        break;
    case VOLUME_BUS_11:
        SetBusVolume(11, self->volume[5] * f);
        break;
    case VOLUME_BUS_14:
        SetBusVolume(14, self->volume[6] * f);
        break;
    case VOLUME_BUS_15:
        SetBusVolume(15, self->volume[7] * f);
        break;
    }
}

/* @from 0x01c858
   The present level of one of the first three. */
float CSound_GetVolume(CSound *self, int which)
{
    switch (which) {
    case VOLUME_MUSIC:
        return GetBusVolume(30);
    case VOLUME_EFFECTS:
        return GetBusVolume(28);
    case VOLUME_VOICE:
        return GetBusVolume(29);
    }
    return 0.0f;
}

/* @from 0x01c8b0
   Reads a whole file of the data folder into new memory, with a 0 behind it. The game cannot go on
   without it. */
void *CSound_ReadFile(CSound *self, const char *name)
{
    int fd = OpenDataFile(name, 0, 2);
    int size;
    char *buf;

    if (fd < 0) {
        fprintf(stderr, "sound: cannot open %s\n", name);
        exit(1);
    }
    size = GetDataFileSize(fd);
    buf = malloc((size_t)size + 1);
    ReadDataFile(fd, buf, size);
    buf[size] = 0;
    CloseDataFile(fd);
    return buf;
}

/* @from 0x01c96c
   Loads and pushes a bank that is in no package: the original reads name.phd, or name.p3d for a 3D
   bank, and name.pbd. The disc has none, and nobody asks for one. */
int CSound_LoadBank(CSound *self, const char *name, int is3d, uint16_t *out)
{
    char hd[80], bd[80];
    BankHeader *h;
    const BankData *d;

    snprintf(hd, sizeof hd, "%s.%s", name, is3d ? "p3d" : "phd");
    snprintf(bd, sizeof bd, "%s.pbd", name);
    h = rr_pack_get("Sound", hd);
    d = rr_pack_get("Sound", bd);
    if (!h || !d)
        return NUSOUND_BAD_NAME;
    return CSound_PushBank(self, h, d, is3d, out);
}
