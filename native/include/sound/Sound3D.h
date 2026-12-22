/* Sound3D.h: sounds with a place in the world (src/sound/Sound3D.cpp, Sound3DPlay.cpp). */
#ifndef RR_SOUND_SOUND3D_H
#define RR_SOUND_SOUND3D_H

#include "rr/rr_math.h"
#include "sound/NuSound.h"
#include "sound/SoundBank.h"

/* A voice followed in the world (80 bytes). */
typedef struct Voice3D {
    int32_t active;             /* placed since the last update */
    RR_ALIGN(16) Vec3 pos;
    RR_ALIGN(16) Vec3 vel;
    RR_ALIGN(16) Vec3 x;        /* direction; kept, not used */
    Sound3DParams *params;
    SoundReq *req;
} Voice3D;
RR_SIZE32(Voice3D, 0x50);
RR_OFF32(Voice3D, params, 0x3c);

typedef struct C3DSound {
    Sound3DParams *bank[64];
    Vec4 lpos;                  /* the listener */
    Vec4 lvel;
    Vec4 lmove;                 /* the way it looks */
    Vec4 lup;
    Voice3D v[32];
    float distanceRange;
    float doppler;              /* the pitch scale's limit */
    float dopplerScale;
} C3DSound;
RR_SIZE32(C3DSound, 0xb50);
RR_OFF32(C3DSound, lpos, 0x100);
RR_OFF32(C3DSound, v, 0x140);

extern C3DSound *g_sound3D;

int C3DSound_SetUp(C3DSound *self);
int C3DSound_Step(C3DSound *self, int flags);
void C3DSound_SetToneParams(C3DSound *self, int ch, uint16_t bank, uint16_t tone);
void C3DSound_PlaceVoice(C3DSound *self, SoundReq *r, const Vec4 *pos, const Vec4 *vel, const Vec4 *x);
void C3DSound_SetPitch(C3DSound *self, int ch, int16_t pitch);
void C3DSound_SetListener(C3DSound *self, const Vec4 *pos, const Vec4 *vel, const Vec4 *move, const Vec4 *up);
int C3DSound_SetBankParams(C3DSound *self, int n, uint16_t bank, Sound3DParams *p);
int C3DSound_FreeLastParams(C3DSound *self);
float C3DSound_Attenuation(C3DSound *self, const Vec4 *pos, uint16_t bank, uint16_t tone);

/* The interface (Sound3DPlay.cpp). A sound too far away to hear is not started. */
enum { SOUND3D_TOO_FAR = (int)0x8000001b };

void CreateSound3D(void);
int DeleteSound3D(void);
int Sound3DKeyOnPlain(uint16_t name, uint16_t tone, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r);
int Sound3DKeyOn(uint16_t name, uint16_t tone, int16_t pan, int16_t pitch, float vol, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r);
int Sound3DKeyOnHandlePlain(uint16_t bank, uint16_t tone, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r);
int Sound3DKeyOnHandle(uint16_t bank, uint16_t tone, int16_t pan, int16_t pitch, float vol, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r);
int Sound3DKeyOnBusPlain(uint16_t name, uint16_t tone, int8_t bus, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r);
int Sound3DKeyOnBus(uint16_t name, uint16_t tone, int8_t bus, int16_t pan, int16_t pitch, float vol, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r);
int Sound3DKeyOnBusHandlePlain(uint16_t bank, uint16_t tone, int8_t bus, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r);
int Sound3DKeyOnBusHandle(uint16_t bank, uint16_t tone, int8_t bus, int16_t pan, int16_t pitch, float vol, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r);
int Sound3DMove(const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r);
/* The first argument is not used. */
int Sound3DUpdate(int unused, int16_t pitch, float vol, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r);
int Sound3DKeyOff(SoundReq *r);
int Sound3DSetListener(const Vec4 *pos, const Vec4 *vel, const Vec4 *move, const Vec4 *up);
int Sound3DSetDopplerScale(float v);
int Sound3DEmptyCall(void);
int Sound3DSetDopplerScale2(float v);
int Sound3DLoadBank(BankHeader *bank, const BankData *data, uint16_t *id);
void Sound3DReleaseLastBank(void);
int Sound3DStep(int ms);

#endif
