/* @cflags: -fno-math-errno */
/* The 3D sound object (retail 0x114234 to 0x114a4c): the listener's position, velocity and
   orientation, the per-bank tables of 3D sound parameters, and 32 tracked voices with their
   positions. Each update turns every registered voice into a pan angle, a distance
   attenuation and a Doppler pitch scale, and stops voices that become inaudible. The
   attenuation is 1 inside a sound's near distance and falls linearly to 0 at its far one. */

struct SoundReq;

/* A vector as the VFPU helpers (0x1154c4...) use it: 16 bytes. */
struct Vec4 {
    float x, y, z, w;
};

static inline Vec4 operator-(const Vec4 &a, const Vec4 &b)
{
    Vec4 r;

    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    return r;
}

/* A position as voices keep it. */
struct Vec3 {
    float x, y, z;

    void Set(float ax, float ay, float az)
    {
        x = ax;
        y = ay;
        z = az;
    }
};

/* A 3D sound's distance parameters (24 bytes per sound of a bank). */
struct Sound3DParams {
    int m0[3];
    float far;
    float nearDist;
    float mid;
};

/* A tracked voice (80 bytes). */
struct Voice3D {
    int active;
    int m4[3];
    Vec4 pos;
    Vec4 vel;
    Vec3 x;
    Sound3DParams *params;
    SoundReq *req;
    int m68[3];
};

/* The part of a SAS voice's state used here (0x10d160). */
struct SasVoice3 {
    char m0[44];
    float atten;
    char m48[8];
    short pan;
};

extern "C" {
float *GetSound3DParams(void);
SasVoice3 *GetSasVoice(int a, int ch);
int SetVoicePitch(int ch, short pitch);
void SetVoicePitchScale(int ch, float scale);
int Sound3DKeyOff(SoundReq *r);
float sqrtf(float x);
void f_115570(Vec4 *eye, Vec4 *at, Vec4 *up);
Vec4 *f_115554(Vec4 *out, Vec4 *in);
Vec4 *f_1154c4(Vec4 *out, Vec4 *a, Vec4 *b);
Vec4 *f_1154dc(Vec4 *out, Vec4 *a);
float f_115514(Vec4 *a, Vec4 *b);
float f_115534(Vec4 *a);
float f_115744(float x);
float f_115380(float x);
float f_115354(float x);
}

class C3DSound {
public:
    Sound3DParams *bank[64];
    Vec4 lpos;              /* listener */
    Vec4 lvel;
    Vec4 lmove;
    Vec4 lup;
    Voice3D v[32];
    float m2880;
    float doppler;          /* the Doppler pitch scale's limit */
    float dopplerScale;

    int SetUp();
    int Step(int flags);
    void SetToneParams(int ch, unsigned short b, unsigned short idx);
    void PlaceVoice(SoundReq *r, Vec4 *pos, Vec4 *vel, Vec4 *x);
    void SetPitch(int ch, short pitch);
    void SetListener(Vec4 *pos, Vec4 *vel, Vec4 *move, Vec4 *up);
    int SetBankParams(int n, unsigned short b, Sound3DParams *p);
    int FreeLastParams();
    float Attenuation(Vec4 *pos, unsigned short b, unsigned short idx);
};

/* @implements 0x114234 us _ZN8C3DSound5SetUpEv
   WHAT IT DOES: Takes the 3D settings from the mixer configuration and clears the listener,
   the bank tables and the voices. */
int C3DSound::SetUp()
{
    float *cfg = GetSound3DParams();
    int i;

    m2880 = cfg[0];
    dopplerScale = cfg[2];
    doppler = cfg[3];
    lmove.z = 0;
    lmove.y = 0;
    lmove.x = 0;
    lup.z = 0;
    lup.y = 0;
    lup.x = 0;
    lvel.z = 0;
    lvel.y = 0;
    lvel.x = 0;
    lpos.z = 0;
    lpos.y = 0;
    lpos.x = 0;
    for (i = 0; i < 64; i++)
        bank[i] = 0;
    for (i = 0; i < 32; i++) {
        v[i].active = 0;
        v[i].params = 0;
        v[i].req = 0;
        v[i].x.z = 0;
        v[i].x.y = 0;
        v[i].x.x = 0;
        v[i].vel.z = 0;
        v[i].vel.y = 0;
        v[i].vel.x = 0;
        v[i].pos.z = 0;
        v[i].pos.y = 0;
        v[i].pos.x = 0;
    }
    return 0;
}

/* @draft 0x114300 us _ZN8C3DSound4StepEi
   WHAT IT DOES: The 3D update. When the listener moves, rebuilds the listener's view
   (0x115570) and, for every voice registered since the last update, sets its pan from the
   angle to the listener, its attenuation from the distance, and its pitch from the Doppler
   shift of the relative velocity (clamped to the configured limit), stopping voices that
   become inaudible. flags >> 4 is the frame time.
   DRAFT: 30 of 296 words differ, all FP register choices in the pan angle: retail keeps the
   zero constant and the angle in f4 (the z == 0, x >= 0 case uses the constant itself as the
   angle) and the relative z in f3; here zero is f0, the angle f3 and z f4.
   Remaining difference (diagnosed 2026-11-16, root is sched1, not global): in the join block
   (pan div + distance) sched1 ranks the pan div 289 at priority 35 below the muls (47) and the
   rel.y load 298 (50), so the order is y load, x*x, z*z, y*y, div. local-alloc then gives qty
   {y, y*y} (5 refs, life 7) priority over {x*x, sum, sum} (6 refs, life 10), so y takes f0 and
   x*x f1; rel.x (409) follows x*x into f1, which pushes rel.z to f4 and the angle to f3 and
   breaks the angle/zero tie. Retail's block order is div, y load, params load, nearDist load,
   x*x, y*y, z*z (faddmul unit busy 28 cycles behind the div), i.e. retail's div outranked the
   muls: its path to the block end must be >= 48, which the current dependences can't give
   (div 30 + fix 4 + store 1). One shape that would: the sv->pan store ordered before the
   v[i].params / nearDist loads (a memory dependence), giving div ~48. Not tried (no evidence
   yet of what in retail makes that store alias those loads). */
int C3DSound::Step(int flags)
{
    Vec4 t;
    Vec4 rel;
    Vec4 a;
    Vec4 b;
    Vec4 na;
    Vec4 nb;
    int i;

    if (lmove.x == 0.0f && lmove.y == 0.0f && lmove.z == 0.0f)
        return 0;
    t.x = lpos.x + lmove.x;
    t.y = lpos.y + lmove.y;
    t.z = lpos.z + lmove.z;
    f_115570(&lpos, &t, &lup);
    for (i = 0; i < 32; i++) {
        if (v[i].active == 1) {
            SasVoice3 *sv = GetSasVoice(0, i);
            Sound3DParams *p;
            float ang, dist, f;

            v[i].active = 0;
            f_115554(&rel, &v[i].pos);
            if (0.0f < rel.z) {
                if (0.0f < rel.x)
                    ang = 3.14159274f - f_115744(rel.x / rel.z);
                else
                    ang = -3.14159274f - f_115744(rel.x / rel.z);
            } else if (rel.z == 0.0f) {
                if (rel.x < 0.0f)
                    ang = 1.57079637f;
                else
                    ang = 0.0f;
            } else {
                ang = -f_115744(rel.x / rel.z);
            }
            sv->pan = (int)(ang / 0.0247f);
            dist = sqrtf(rel.x * rel.x + rel.y * rel.y + rel.z * rel.z);
            p = v[i].params;
            if (dist < p->nearDist)
                sv->atten = 1.0f;
            else if (dist < p->mid)
                sv->atten = 1.0f - (dist - p->nearDist) / (p->far - p->nearDist);
            else if (dist < p->far)
                sv->atten = 1.0f - (p->mid - p->nearDist) / (p->far - p->nearDist);
            else
                sv->atten = 0.0f;
            f_1154c4(&a, &v[i].vel, &lvel);
            f_1154c4(&b, &v[i].pos, &lpos);
            if ((a.x == 0.0f && a.y == 0.0f && a.z == 0.0f) || (b.x == 0.0f && b.y == 0.0f && b.z == 0.0f)) {
                f = 1.0f;
            } else {
                float c, ang2, len;

                f_1154dc(&na, &a);
                f_1154dc(&nb, &b);
                c = f_115514(&na, &nb);
                if (!(-1.0f <= c))
                    continue;
                if (!(c <= 1.0f))
                    continue;
                float dt;

                ang2 = f_115380(c);
                len = f_115534(&a);
                dt = (unsigned int)flags >> 4;
                f = 1.0f - dopplerScale * len * f_115354(ang2) * 60.0f / dt / 340.0f;
            }
            if (doppler < f)
                f = doppler;
            if (f < 1.0f / doppler)
                f = 1.0f / doppler;
            SetVoicePitchScale(i, f);
            if (1.5f < sv->atten)
                sv->atten = 1.5f;
            if (sv->atten <= 0.001f)
                Sound3DKeyOff(v[i].req);
        }
    }
    return 0;
}

/* @implements 0x1147a0 us _ZN8C3DSound13SetToneParamsEitt
   WHAT IT DOES: Gives voice ch the 3D parameters of sound idx of bank b. */
void C3DSound::SetToneParams(int ch, unsigned short b, unsigned short idx)
{
    v[ch].params = &bank[b][idx];
}

/* @draft 0x1147dc us _ZN8C3DSound10PlaceVoiceEP8SoundReqP4Vec4S3_S3_
   WHAT IT DOES: Registers sound r's voice for this update at a position with a velocity.
   DRAFT: the same stores, scheduled differently: retail loads each source vector z, x, y
   before its stores (as 0x114890 does) and reads the voice index into v0. */
void C3DSound::PlaceVoice(SoundReq *r, Vec4 *pos, Vec4 *vel, Vec4 *x)
{
    int ch = *(int *)r;

    v[ch].pos.x = pos->x;
    v[ch].pos.y = pos->y;
    v[ch].pos.z = pos->z;
    v[ch].vel.x = vel->x;
    v[ch].vel.y = vel->y;
    v[ch].vel.z = vel->z;
    v[ch].x.Set(x->x, x->y, x->z);
    v[ch].req = r;
    v[ch].active = 1;
}

/* @implements 0x114854 us _ZN8C3DSound8SetPitchEis
   WHAT IT DOES: Sets voice ch's pitch offset in its request and on the voice (0x10fb44). */
void C3DSound::SetPitch(int ch, short pitch)
{
    *(short *)((char *)v[ch].req + 28) = pitch;
    SetVoicePitch(ch, pitch);
}

/* @implements 0x114890 us _ZN8C3DSound11SetListenerEP4Vec4S1_S1_S1_
   WHAT IT DOES: Sets the listener's position, velocity, movement and up vectors. */
void C3DSound::SetListener(Vec4 *pos, Vec4 *vel, Vec4 *move, Vec4 *up)
{
    lpos.x = pos->x;
    lpos.y = pos->y;
    lpos.z = pos->z;
    lvel.x = vel->x;
    lvel.y = vel->y;
    lvel.z = vel->z;
    lmove.x = move->x;
    lmove.y = move->y;
    lmove.z = move->z;
    lup.x = up->x;
    lup.y = up->y;
    lup.z = up->z;
}

/* @implements 0x1148f4 us _ZN8C3DSound13SetBankParamsEitP13Sound3DParams
   WHAT IT DOES: Sets bank b's 3D parameter table. */
int C3DSound::SetBankParams(int n, unsigned short b, Sound3DParams *p)
{
    bank[b] = p;
    return 0;
}

/* @implements 0x11490c us _ZN8C3DSound14FreeLastParamsEv
   WHAT IT DOES: Frees every bank's 3D parameter table. */
int C3DSound::FreeLastParams()
{
    int i;

    for (i = 63; i >= 0; i--) {
        if (bank[i]) {
            delete[] bank[i];
            bank[i] = 0;
            break;
        }
    }
    return 0;
}

/* @draft 0x114958 us _ZN8C3DSound11AttenuationEP4Vec4tt
   WHAT IT DOES: The distance attenuation of sound idx of bank b at a position: 1 inside its
   near distance, falling linearly towards its far distance, 0 beyond.
   DRAFT: the comparisons and returns match; the difference vector's loads and FP registers
   at the start are scheduled differently (retail loads the listener's z before the first
   subtraction). */
float C3DSound::Attenuation(Vec4 *pos, unsigned short b, unsigned short idx)
{
    Vec3 d;
    Sound3DParams *p;
    float dist;
    float x = pos->x;
    float y = pos->y;
    float z = pos->z;

    d.x = lpos.x - x;
    d.y = lpos.y - y;
    d.z = lpos.z - z;
    p = &bank[b][idx];
    dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (dist < p->nearDist)
        return 1.0f;
    if (dist < p->mid)
        return 1.0f - (dist - p->nearDist) / (p->far - p->nearDist);
    if (dist < p->far)
        return 1.0f - (p->mid - p->nearDist) / (p->far - p->nearDist);
    return 0.0f;
}
