/* SasVoice.h: starting tones on voices, and fading them (src/sound/SasVoice.c). */
#ifndef RR_SOUND_SASVOICE_H
#define RR_SOUND_SASVOICE_H

#include "sound/NuSound.h"
#include "sound/SoundBank.h"

/* A volume fade of one voice (16 bytes). */
typedef struct Fade {
    float   step;               /* per tick */
    int32_t count;              /* ticks left */
    int32_t stop;               /* stop the sound when the fade ends */
    SoundReq *req;
} Fade;
RR_SIZE32(Fade, 0x10);

extern Fade g_soundFades[32];
extern int32_t g_samplesPlayed;
extern uint32_t g_soundRandomState;
extern int32_t g_soundOutputMode;
extern int32_t g_nextSoundKey;
extern uint8_t g_levelCurves[2][256] RR_DATA(0x1d77b8);     /* level against 255 - level */
extern const uint8_t g_panTable[128] RR_DATA(0x1d79b8);

int nuSoundFade(int n, SoundReq *r, float target);
int nuSoundFadeKeyOnID(uint16_t name, uint16_t tone, int n, SoundReq *r, float vol);
int SoundFadeKeySetOnID(uint16_t name, uint16_t tone, int16_t pan, int16_t pitch, float vol, int n, SoundReq *r);
int SoundFadeKeyOnHandle(uint16_t bank, uint16_t tone, int n, SoundReq *r, float vol);
int SoundFadeKeySetOnHandle(uint16_t bank, uint16_t tone, int16_t pan, int16_t pitch, float vol, int n, SoundReq *r);
int nuSoundFadeKeyOff(int n, SoundReq *r);
int SoundFadeCancel(SoundReq *r);
void StepSoundFades(int dt);

int FadeSoundTo(int n, SoundReq *r, float target);
int FadeInSound(uint16_t name, uint16_t tone, int n, SoundReq *r, float vol);
int FadeInSoundSet(uint16_t name, uint16_t tone, int16_t pan, int16_t pitch, float vol, int n, SoundReq *r);
int FadeInSoundHandle(uint16_t bank, uint16_t tone, int n, SoundReq *r, float vol);
int FadeInSoundHandleSet(uint16_t bank, uint16_t tone, int16_t pan, int16_t pitch, float vol, int n, SoundReq *r);
int FadeOutSound(int n, SoundReq *r);
int CancelSoundFade(SoundReq *r);
void AdvanceFades(int dt);

int StartSasSystem(void);
void StopSasSystem(void);
int StepSasSystem(void);
int StopSasVoice(int ch);

void FillSoundRequest(SoundReq *r, int ch, int bank, uint16_t tone, float vol, int16_t pan, int16_t pitch);
void FillNewSoundRequest(SoundReq *r, int ch, int bank, uint16_t tone, float vol, int16_t pan, int16_t pitch);
void DrawToneVariations(BankTone *e, int *vol, int16_t *pan, int16_t *pitch);
int StartToneLink(uint16_t bank, uint16_t tone, int flag, SoundReq *q);
float PitchRatio(int16_t cents);
void SetVoiceVolPanPitch(int ch, int16_t pan, int16_t pitch, float vol);
void SetVoiceVolume(int ch, float vol);
void SetVoicePan(int ch, int16_t pan);
void SetVoicePitch(int ch, int16_t pitch);
void SetVoicePitchScale(int ch, float scale);
void ResetSasVoices(void);
/* mode 1 keeps the request's key and delay (a start that had waited). bus -1: the tone's own. */
int StartTone(uint16_t bank, uint16_t tone, int16_t pan, int16_t pitch, SoundReq *q, int mode, float vol, int bus, float gain);
uint32_t NuSoundRandom(void);
int ReadToneDelay(uint16_t bank, uint16_t tone, SoundReq *r);
int ReadToneLink(uint16_t bank, uint16_t tone, SoundVoice *v);
int StartRequestedTone(uint16_t bank, uint16_t tone, SoundReq *r);
int WrapPan(int pan);
int CurveLevel(int curve, int level);
void PanGains(int pan, int *l, int *r);
int LoadLevelCurve(const uint8_t *src, int curve);
void SetSoundOutputMode(int x);
int GetSoundOutputMode(void);

#endif
