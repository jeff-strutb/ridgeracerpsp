/* The RCO viewer (retail 0x0e5460 to 0x0e6854): the small scene viewer of the race code. It
   owns a camera (a position, a lens and an orientation), a scene object (2736 bytes) set up
   from an RTS file ("RCOViewerInit"), two sprite sources (the size of the picture they fit
   to) and two lights that are set up from the course's lighting. Drawing it takes the camera
   from the sprite positions, lights the scene from the course lighting and records the scene
   into the display list. */

#include <stdlib.h>

struct Matrix;
struct Matrix;
void SwitchPixelFormat(int psm, unsigned int fill);
unsigned int *NextCallListStart();
void CloseCallList(unsigned int *p);
void BeginCallList();
void EndCallList();
void StoreTransform(Matrix *);
void PushTransform();
void PopTransform();
void LoadTransform(const Matrix *);

struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

struct Matrix {
    float m[16];
} __attribute__((aligned(16)));

extern "C" {
void Printf(char *buf, int size, const char *fmt, ...);
float TanRational(float x);
void *WrapAngle(float *p);
void SetIdentityTransform(void);
void RotateX(float a);
void RotateY(float a);
void RotateZ(float a);
void SetTranslation(float x, float y, float z);
void InvertTransform(void);
Vec4 *Vec3Normalize(Vec4 *d, const Vec4 *a);
Vec4 *Vec3TransformDirection(Vec4 *d, const Vec4 *a);
int Vec3Project(Vec4 *d, const Vec4 *a);
void _ZN5CView7SetView(void *v, Matrix *m);
void GuLight(int light, int what, int n, const Vec4 *v);
void GuLightSpot(int light, float a, float b, const Vec4 *v);
void GuLightAtt(int light, float a, float b, float c);
void GuLightColor(int light, int what, int color);
extern char g_logBuffer[];
}

/* A camera motion's data: the number of its keys at +4. */
struct MotionData {
    char p0[4];
    unsigned short keys;
};

/* A camera motion being played (80 bytes): its data, the time asked for, the time held to the
   last key, and the position and angles found there. */
struct Motion {
    MotionData *data;
    int m4, m8, m12, m16, m20, m24;
    float time;             /* +28: the time asked for, at most the last key's */
    int m32;
    float wantedTime;       /* +36 */
    char p40[8];
    Vec4 pos;
    Vec4 rot;
};

/* A spot light (80 bytes): the falloff of its cone, its attenuation, where it stands and
   points, and its colours. */
struct Light {
    float exponent, cutoff;
    float constant, linear, quadratic;
    float x, y, z;
    float dirX, dirY, dirZ;
    int diffuseR, diffuseG, diffuseB;
    int ambientR, ambientG, ambientB;
    int specularR, specularG, specularB;
};

/* A key of a camera motion (32 bytes): a position and three angles in 16 bit turns. */
struct Key {
    float x, y, z;
    char p12[12];
    short a, b, c;
    char p30[2];
};
extern "C" Key BuildKeyAtTime(Motion *s, int a, int b);

/* The scene's lens settings, as far as the viewer reads them. */
struct Lens {
    char p0[52];
    float m52;
    char p56[8];
    float m64;
};

/* The scene object the viewer owns (2736 bytes). */
struct Scene {
    Vec4 pos;
    Vec4 rot;
    char p32[192];
    float m224;
    char p228[12];
    float m240;
    char p244[12];
    float m256;
    char p260[12];
    float m272;
    char p276[12];
    Lens *m288;
    int m292;
    int m296;
    int m300;
    char p304[64];
    Matrix m368;
    char p432[1504];
    Vec4 light;
    char p1952[16];
    int m1968;
    char p1972[4];
    int m1976;
    char p1980[4];
    int m1984;
    char p1988[6];
    unsigned char m1994;
    char p1995[731];
    unsigned char m2726;
    char p2727[9];
};


/* The course data the viewer searches for the environment map texture: groups of items
   whose entries have a type word and a pointer to the texture address. */
struct Ent {
    int m0;
    int *type;
    int m8, m12;
    int *tex;
};
struct Itm {
    unsigned long n;
    Ent *e[1];
};
struct Grp {
    char p0[6];
    unsigned short n;
    Itm *i[1];
};
struct Slot {
    Grp *g;
    char p4[60];
};
struct Top {
    int m0;
    long n;
};
struct Slots {
    char hdr[16];
    Slot s[1];
};
struct Dir {
    Top *top;
    Slots *slots;
};

/* The course lighting the map manager holds (at +12512): the colours the viewer lights its
   scene with (each three floats), the light direction and the light class. */
struct LightSetup {
    char p0[16];
    float c1[3];
    char p28[4];
    float c0[3];
    char p44[4];
    float dir[3];
    char p60[20];
    float c2[3];
    char p92[4];
    float c3[3];
    char p108[4];
    float c4[3];
    char p124[4];
    float c5[3];
    char p140[4];
    float m144;
    float m148;
    char p152[80];
    int m232;
    float m236;
    float m240;
    char p244[136];
    int cls;
    float m384;
    char p388[104];
    int m492;
    float m496;
};

/* The map manager, as far as the viewer uses it. */
struct MapMgr {
    char p0[12144];
    Dir dir;
    char p12152[88];
    char areas[272];
    LightSetup light;
};
extern MapMgr g_mapManager;
extern unsigned char g_pictureFadeOn;

/* The viewer: a camera (position, lens, orientation), the scene, the two sprite sources and
   the two lights. */
class RcoViewer {
public:
    RcoViewer();
    ~RcoViewer();

    Vec4 pos;
    char p16[272];
    char view[192];         /* 288: the view matrix and the two after it */
    float halfAngle;        /* 480: half the lens's angle */
    float aspect;
    float zNear;
    float zFar;
    float scale;
    int m500;
    int w;                  /* 504: the picture and its centre on the screen */
    int h;
    int x;
    int y;
    float halfW;
    float halfH;
    float m528;
    float m532;
    char p536[32];
    int m568;
    int m572;
    char p576[32];
    float rx, ry, rz;       /* 608 */
    char p620[36];
    int m656;
    char p660[4];
    int m664;
    char p668[20];
    Vec4 lastPos;           /* 688: where the motion put the camera */
    float m704;
    char p708[44];
    Scene *scene;           /* 752 */
    char p756[12];
    Motion camera;          /* 768 */
    Motion car;             /* 848 */
    float wheelTurn0;        /* 928: how far the two pairs of wheels have turned */
    float wheelTurn1;
    char p936[8];
    Vec4 lastCarPos;
    int envMap;             /* 960: the environment map's texture address */
    Light spot1;            /* 964 */
    Light spot2;            /* 1044 */
};

/* Functions of this file that earlier ones call. */
extern "C" {
void RcoViewerResetCamera(RcoViewer *unused, RcoViewer *v);
void MotionClear(Motion *p, int unused);
void MotionSeek(Motion *s);
float MotionLength(Motion *s);
void RcoViewerPlaceCamera(RcoViewer *v, RcoViewer *c, float size);
void SendSpotLight(Light *l, int idx, Matrix *m);
void SetupSpotLight(Light *l, int idx, int cls);
}

/* Sets up the lens and screen settings that go with the viewer's picture size: its own
   size scaled by the lens and the clip volume's depth range (the second pass overrides the
   near and far planes). */
static inline void SetScreen(RcoViewer *v, int w, int h)
{
    v->w = v->m500 * w;
    v->h = h;
    v->x = 2048;
    v->y = 2048;
    v->halfW = w * 0.5f;
    v->halfH = h * 0.5f;
    v->m528 = 1400.0f;
    v->m532 = 1400.0f;
}

/* Sets the lens from its full angle in radians, and the scale that goes with it. */
static inline void SetLens(RcoViewer *v, float angle)
{
    v->halfAngle = angle * 0.5f;
    v->scale = 1.0f / TanRational(v->halfAngle);
}

/* @draft 0x0e5460 us _ZN9RcoViewerC2Ev
   WHAT IT DOES: The viewer at the start: a lens of 60 degrees with its scale, an aspect of
   1.7647, the near and far planes, a 480 by 272 picture and the camera at the origin; and the
   screen switched to the 32 bit format. */
/* @draft 0x0e55c0 us _ZN9RcoViewerC1Ev
   WHAT IT DOES: The complete-object copy of the constructor. */
RcoViewer::RcoViewer()
{
    float angle = 1.0471967f;

    m500 = 1;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    SetLens(this, angle);
    aspect = 1.7647059f;
    zNear = 300.0f;
    zFar = 2000000.0f;
    SetScreen(this, 480, 272);
    SetLens(this, angle);
    zNear = 300.0f;
    zFar = 3000000.0f;
    SetLens(this, angle);
    rx = 0.0f;
    ry = 0.0f;
    rz = 0.0f;
    m656 = 0;
    SwitchPixelFormat(3, 0);
}

/* @implements 0x0e5720 us _ZN9RcoViewerD2Ev
   WHAT IT DOES: Switches the screen back to the 16 bit format. */
/* @implements 0x0e5740 us _ZN9RcoViewerD1Ev
   WHAT IT DOES: The complete-object copy of the destructor. */
RcoViewer::~RcoViewer()
{
    SwitchPixelFormat(1, 0);
}

extern "C" {
void *LoadTexturesIntoArea(int area, void *file, int id);
void _ZN9CCarModel10SetupModelEPviS0_i(Scene *s, void *a, int b, void *c, void *d);
void CCarModelC1Ev(void *p);
void MapManager12AllocateFree(MapMgr *mm, void *pack, int area);
void MapManager8AllocateE(MapMgr *mm, void *model, void *texMem, void *mapClip, void *event, void *envC,
              void *envD, void *motion, void *roadArea, void *danmen, void *runOffArea,
              void *runOffPoly, void *roadPoly, void *wallHit, void *lightPoint,
              void *shadePoly, int reverse);
void CourseAreas8f_0e1fc8(void *areas, void *road, int roadSize, void *danmen);
void PictureFadeStart(int a);
}

/* @draft 0x0e5760 us RcoViewerInit
   WHAT IT DOES: Initialises the viewer from an RTS file ("RCOViewerInit"): hands the course
   data (model, textures, clip, event, environment and motion data) to the map manager and
   sets up the course's collision areas, the camera at the origin, and creates the scene
   object and loads it from the file (a message and abort when it is not an RTS file). Sets
   up the two sprite sources, clears the viewer's own light and tracking state, searches the
   course data for the environment map texture address (the first entry of type 2 or 3),
   and sets both lights up from the course's light class.
   DRAFT: same size and the same calls and loops; the register of the scene pointer reloaded
   for its last-argument store (retail v1/v0, here s0/v0) and the search loop's registers and
   bottom (retail keeps the counter step and the break test after the type test, here the
   step and the bound compare are hoisted above it and every loop register is one higher)
   differ: 32 of 175 words.
   Diagnosis (sched1 dump): sched1's interblock pass makes 3 speculative motions: the k++
   (insn 327) and the k < n compare (252) leave the loop latch for the loop's top block
   (e = it->e[k]), which keeps the compare result live across the body (hence every loop
   register one higher). Retail did not hoist them: its k++ sits in the m960-test block and
   the compare stays in the latch. Not yet known what in retail's source stops that motion
   (same CFG and block count; is_cfg_nonregular would, e.g. an EH handler in the function,
   but retail is the same size, so no landing pad). No source change tried. */
extern "C" void RcoViewerInit(RcoViewer *v, void *p2, void *p3, void *p4, void *p5, void *p6,
                         void *p7, void *p8, void *p9, void *p10, void *p11, void *p12,
                         void *p13, void *p14, int p15, void *p16, void *p17, void *p18)
{
    MapMgr *mm = &g_mapManager;
    Scene *sc;
    int i, j;
    unsigned long k;

    CourseAreas8f_0e1fc8(mm->areas, p13, p15, p14);
    MapManager12AllocateFree(mm, p6, 2);
    MapManager8AllocateE(mm, p5, p7, p8, p9, p10, p11, p12, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    RcoViewerResetCamera(v, v);
    sc = (Scene *)operator new(2736);
    CCarModelC1Ev(sc);
    v->scene = sc;
    if (!LoadTexturesIntoArea(2, p3, 0)) {
        Printf(g_logBuffer, 1, "Error(RCOViewerInit) : This RTS File is not RTS file.\n");
        abort();
    }
    _ZN9CCarModel10SetupModelEPviS0_i(v->scene, p2, 2, p4, p18);
    v->scene->m296 = (int)p18;
    MotionClear(&v->camera, (int)p17);
    MotionClear(&v->car, (int)p16);
    v->wheelTurn1 = 0;
    v->wheelTurn0 = 0;
    v->lastCarPos.z = 0;
    v->lastCarPos.y = 0;
    v->lastCarPos.x = 0;
    v->envMap = 0;
    Dir *d = &mm->dir;
    for (i = 0; i < d->top->n; i++) {
        Grp *g = d->slots->s[i].g;
        for (j = 0; j < g->n; j++) {
            Itm *it = g->i[j];
            k = 0;
            while (k < it->n) {
                Ent *e = it->e[k];
                if (e->type) {
                    if (*e->type == 2)
                        goto set;
                    if (*e->type == 3) {
                    set:
                        v->envMap = *e->tex;
                    }
                }
                k++;
                if (v->envMap)
                    break;
            }
        }
    }
    Printf(g_logBuffer, 1024, "CarGet StaticEnvMap TexAddr : %p\n", v->envMap);
    PictureFadeStart(3);
    MapMgr *m2 = &g_mapManager;
    LightSetup *ls = &m2->light;
    g_pictureFadeOn = 1;
    SetupSpotLight(&v->spot1, 0, ls->cls);
    SetupSpotLight(&v->spot2, 1, ls->cls);
}

/* A scene or map destructor pair the viewer calls on shutdown. */
extern "C" {
void MapManager6Delete(void *mm);
void _ZN9CCarModel7ReleaseEv(Scene *s);
void PictureFadeUpdate(void);
}

/* @implements 0x0e5a1c us RcoViewerFree
   WHAT IT DOES: Shuts the viewer down: releases the map manager's course, destroys and
   frees the scene object and runs the fade shutdown. */
extern "C" void RcoViewerFree(RcoViewer *v)
{
    MapManager6Delete(&g_mapManager);
    _ZN9CCarModel7ReleaseEv(v->scene);
    ::operator delete(v->scene);
    PictureFadeUpdate();
}

struct MainLoopJobView {
    char p0[14];
    unsigned char m14;
};
extern MainLoopJobView *g_mainLoopJob;

extern "C" {
Vec4 *Vec3Sub(Vec4 *d, const Vec4 *a, const Vec4 *b);
float Vec3Length(const Vec4 *a);
void CarModelPlace(Scene *s, void *world);
void _ZN5CView5Apply(RcoViewer *v);
void GuSpecular(float a);
void GuLightMode(int a);
void GuDisable(int a);
void GuEnable(int a);
void GuFog(int a, float b, float c);
void MapManager6Update(MapMgr *mm, int a, RcoViewer *v);
unsigned int *MapManager4Draw(MapMgr *mm, int a, RcoViewer *v, unsigned int *p);
void GuAmbient(unsigned int c);
unsigned int *WriteRenderState(unsigned int *p);
unsigned int *WriteStencilEnd(unsigned int *p);
void CarModelStartAnimation(Scene *s);
}

static inline void Copy3(float *d, const float *s)
{
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
}

/* A colour from three floats in 0..1 as packed bytes (red lowest). */
static inline int Pack(const float *c)
{
    return (int)(c[0] * 255.0f) | (int)(c[1] * 255.0f) << 8 | (int)(c[2] * 255.0f) << 16;
}

/* Adds the four dither matrix commands. Returns the next command slot. */
static inline unsigned int *WriteDither(unsigned int *p)
{
    p[0] = 0xe2001d0c;
    p[1] = 0xe300f3e2;
    p[2] = 0xe4000c1d;
    p[3] = 0xe500e2f3;
    return p + 4;
}

/* @draft 0x0e5a60 us RcoViewerDraw
   WHAT IT DOES: Draws the viewer for one frame (nothing when the main loop job is busy).
   Aims the camera at the first sprite source, fits the second one with the given size
   setting and puts its position and angles, the course's light direction and the course's
   three colours (packed as bytes) on the scene. Works out how far the second source moved
   since last frame and, when the course's light distance setting is below the given size,
   turns the viewer's two angles back by that distance over the lens's two scales. Sets
   the scene's angle fields, draws it through the model code (the scene's byte flags set,
   the environment texture address passed on when found), then sets the graphics engine's
   three lights up from the course lighting and the viewer's two lights, records the course
   map's display list and the scene's two passes (the second one through the stencil end
   commands) and closes the list.
   DRAFT: 1724 bytes against 1732, 390 of 433 words differ (the score counts a one word
   shift as a mismatch from there on). All 48 calls are in retail's order with the same
   arguments; the difference is instruction scheduling and registers: the colour packing and
   the copies onto the scene (the first 120 instructions after the second call) load and
   store in another order with other float registers, and the closing commands compute the
   list end as a second pointer (retail: addiu v1,v0,16; move a0,v1) rather than adding to the
   returned pointer.
   Tried for that list end: '*p++ = ...' four times then CloseCallList(p): each increment stays a
   separate addiu (no auto-inc folding outside a loop), 1740 bytes, 392 words; reverted.
   Retail's v1 = p + 16 then a0 = v1 means p + 16 lives in its own pseudo that is not the
   argument register (and v1 also carried the first command word): untried candidates are a
   named end pointer computed before the stores. */
extern "C" void RcoViewerDraw(RcoViewer *v, float t)
{
    MapMgr *mm;
    Motion *b;
    Scene *sc;
    float k1, k2, d;
    Vec4 tmp;

    if (g_mainLoopJob->m14)
        return;
    mm = &g_mapManager;
    RcoViewerPlaceCamera(v, v, t);
    b = &v->car;
    b->wantedTime = t;
    MotionSeek(b);
    LightSetup *ls = &mm->light;
    float *dir = ls->dir;
    sc = v->scene;
    Vec4 *bp = &v->car.pos;
    float *lp = &sc->light.x;
    float x = dir[0], y = dir[1], z = dir[2];
    lp[2] = z;
    lp[1] = y;
    lp[0] = x;
    sc->m1968 = Pack(ls->c0);
    sc->m1976 = Pack(ls->c3);
    sc->m1984 = Pack(ls->c5);
    sc->pos = *bp;
    sc->rot = v->car.rot;
    k1 = sc->m288->m64 * 6.28318f;
    k2 = sc->m288->m52 * 6.28318f;
    Vec3Sub(&tmp, bp, &v->lastCarPos);
    d = Vec3Length(&tmp);
    v->lastCarPos = *bp;
    if (ls->m384 < t) {
        v->wheelTurn1 = v->wheelTurn1 - d / k1 * 3.14159f * 2.0f;
        v->wheelTurn0 = v->wheelTurn0 - d / k2 * 3.14159f * 2.0f;
    }
    sc = v->scene;
    sc->m224 = v->wheelTurn0;
    sc->m240 = v->wheelTurn0;
    sc->m256 = v->wheelTurn1;
    sc->m272 = v->wheelTurn1;
    CarModelPlace(sc, v->view);
    v->scene->m2726 = 0;
    v->scene->m1994 = 1;
    if (v->envMap)
        v->scene->m300 = v->envMap;
    BeginCallList();
    _ZN5CView5Apply(v);
    GuSpecular(ls->m144);
    GuLightMode(1);
    float *c4 = ls->c4;
    float *c1 = ls->c1;
    float *c2 = ls->c2;
    GuLightColor(0, 1, 0);
    GuLightColor(0, 2, 0);
    GuLightColor(0, 4, Pack(c4));
    GuLight(0, 0, 6, (Vec4 *)dir);
    GuLightColor(1, 1, Pack(c1));
    GuLightColor(1, 2, Pack(c2));
    GuLightColor(1, 4, 0);
    GuLight(1, 0, 2, (Vec4 *)dir);
    GuLightColor(2, 1, Pack(c1));
    GuLightColor(2, 2, Pack(c2));
    GuLightColor(2, 4, Pack(c4));
    GuLight(2, 0, 6, (Vec4 *)dir);
    GuDisable(11);
    GuDisable(12);
    GuDisable(13);
    GuDisable(14);
    SendSpotLight(&v->spot1, 3, 0);
    GuFog(ls->m232, ls->m236, ls->m240);
    EndCallList();
    mm->light.m492++;
    mm->light.m496 += 1.0f;
    MapManager6Update(mm, 0, v);
    unsigned int *dl = NextCallListStart();
    dl = MapManager4Draw(mm, 0, v, dl);
    CloseCallList(dl);
    BeginCallList();
    GuAmbient(0xff000000);
    GuSpecular(ls->m148);
    SendSpotLight(&v->spot1, 2, &v->scene->m368);
    SendSpotLight(&v->spot2, 3, &v->scene->m368);
    GuEnable(11);
    GuEnable(10);
    GuDisable(12);
    GuEnable(13);
    GuEnable(14);
    EndCallList();
    unsigned int *r = WriteRenderState(NextCallListStart());
    v->scene->m292 = (int)r;
    CarModelStartAnimation(v->scene);
    unsigned int *p = WriteStencilEnd((unsigned int *)v->scene->m292);
    p = WriteDither(p);
    CloseCallList(p);
}

/* @implements 0x0e6124 us RcoViewerResetCamera
   WHAT IT DOES: Puts a viewer at the origin with no turn: its position (the fourth word is
   whatever was in the temporary), the two flags and the three angles all cleared. */
extern "C" void RcoViewerResetCamera(RcoViewer *unused, RcoViewer *v)
{
    float z = 0.0f;
    Vec4 p;
    p.x = z;
    p.y = z;
    p.z = z;
    v->pos = p;
    v->m568 = 0;
    v->rx = z;
    v->ry = z;
    v->rz = z;
    v->m572 = 0;
    v->m704 = z;
    v->m664 = 0;
}

extern float g_lensAngle;

/* @implements 0x0e617c us RcoViewerPlaceCamera
   WHAT IT DOES: Points a viewer's camera at its first sprite source: fits the source (with
   the given size setting), takes the lens from the course's angle (in degrees, halved, with
   its scale), puts the camera at the source's position and turns it to the source's angles,
   then builds the camera matrix from the position and the three angles and hands it to the
   camera.
   Byte-exact: each three-float copy reads all three floats into locals before storing them,
   so each group's loads come ahead of its stores in program order (retail's order). */
extern "C" void RcoViewerPlaceCamera(RcoViewer *v, RcoViewer *c, float size)
{
    Matrix m;
    float a, b, d;
    Motion *s = &v->camera;

    s->wantedTime = size;
    MotionSeek(s);
    c->halfAngle = g_lensAngle / 180.0f * 3.14159f * 0.5f;
    c->scale = 1.0f / TanRational(c->halfAngle);
    Vec4 *p = &s->pos;
    Vec4 *r = &s->rot;
    {
        float x = p->x, y = p->y, z = p->z;
        c->pos.x = x;
        c->pos.y = y;
        c->pos.z = z;
    }
    {
        float x = r->x, y = r->y, z = r->z;
        c->rx = x;
        c->ry = y;
        c->rz = z;
    }
    {
        float x = p->x, y = p->y, z = p->z;
        c->lastPos.x = x;
        c->lastPos.y = y;
        c->lastPos.z = z;
    }
    PushTransform();
    SetIdentityTransform();
    a = c->rz;
    WrapAngle(&a);
    RotateZ(a);
    b = c->ry;
    WrapAngle(&b);
    RotateY(b);
    d = c->rx;
    WrapAngle(&d);
    RotateX(d);
    SetTranslation(c->pos.x, c->pos.y, c->pos.z);
    InvertTransform();
    StoreTransform(&m);
    PopTransform();
    _ZN5CView7SetView(c, &m);
}

/* @implements 0x0e62d0 us RcoViewerLength
   WHAT IT DOES: Returns the width of the wider of the viewer's two sprite sources. */
extern "C" float RcoViewerLength(RcoViewer *v)
{
    Motion *a = &v->camera;
    Motion *b = &v->car;
    float x = MotionLength(a);
    float y = MotionLength(b);
    Motion *w = a;
    if (!(y < x))
        w = b;
    return MotionLength(w);
}

/* @implements 0x0e6334 us MotionClear
   WHAT IT DOES: Clears a sprite source (its texture and settings) and runs its base setup. */
extern "C" void SetupParamBlock(Motion *p);
extern "C" void MotionClear(Motion *p, int unused)
{
    p->wantedTime = 0;
    p->data = 0;
    p->m4 = 0;
    p->m8 = 0;
    p->m12 = 0;
    p->m16 = 0;
    p->m20 = 0;
    p->m24 = 0;
    p->time = 0;
    p->m32 = 0;
    SetupParamBlock(p);
}

/* @implements 0x0e6378 us MotionSeek
   WHAT IT DOES: Fits a sprite source: limits its size setting to the texture's width less
   one, then looks up the position and angles of its two ends and keeps them (the angles in
   radians, from 16 bit turns). */
extern "C" void MotionSeek(Motion *s)
{
    float w = (float)(s->data->keys - 1);
    float t = s->wantedTime;
    s->time = t;
    if (w <= t)
        s->time = w;
    Key r0 = BuildKeyAtTime(s, 0, 0);
    Key r1 = BuildKeyAtTime(s, 0, 1);
    s->pos.x = r0.x;
    s->pos.y = r0.y;
    s->pos.z = r0.z;
    s->rot.x = (float)r1.a * 6.2831855f * 1.52587890625e-05f;
    s->rot.y = (float)r1.b * 6.2831855f * 1.52587890625e-05f;
    s->rot.z = (float)r1.c * 6.2831855f * 1.52587890625e-05f;
}

/* @implements 0x0e6460 us MotionLength
   WHAT IT DOES: Returns the width of a sprite source's texture as a float. */
extern "C" float MotionLength(Motion *s)
{
    return (float)s->data->keys;
}

/* @draft 0x0e6474 us SetupSpotLight
   WHAT IT DOES: Sets up one of the viewer's two lights from the course's light class (1 or
   2): prints which class it is, then fills the light's spot position, direction, spot angles
   and colours with the preset for that class and for light number idx (0 or 1).
   DRAFT: same size and control flow (the four presets share their store tails as in retail);
   about 36 of 150 words differ: the constants take other registers and the stores of each
   preset come out in a different order.
   Diagnosis (sched1/flow2/sched2 dumps): sched1 puts each preset's stores as 76 first, then
   the non-shared ones in source order (20 24 28 36 44 48 52 60 64), then the zero/shared
   ones (0 4 8 12 16 32 40 56 68 72); flow2 cross-jumps that sched1 order into the shared
   tails (retail's tails are the same, so the zero/shared group matches); sched2 then hoists
   the first two int stores above 76. Retail's int stores come out 60 44 76 64 48 52 (ours
   44 48 76 52 60 64), i.e. retail's sched1 order was 76, 60, 44, 64, 48, 52: the m60/m64
   stores rank ahead of m48/m52 in retail. Source order or field types that give that rank
   not yet worked out; no source change tried. */
extern "C" void SetupSpotLight(Light *l, int idx, int cls)
{
    if (cls == 1) {
        Printf(g_logBuffer, 1024, "==== CarGet Spot Light Class 1 ====\n");
        if (idx == 0) {
            l->exponent = 10.0f;
            l->cutoff = 0;
            l->constant = 1.0f;
            l->linear = 0;
            l->quadratic = 0;
            l->x = -0.6f;
            l->y = 6.0f;
            l->z = -11.0f;
            l->dirX = 0;
            l->dirY = 1.0f;
            l->dirZ = 0;
            l->ambientR = 60;
            l->ambientG = 50;
            l->ambientB = 60;
            l->diffuseR = 166;
            l->diffuseG = 156;
            l->diffuseB = 150;
            l->specularR = 128;
            l->specularG = 128;
            l->specularB = 128;
        } else {
            l->exponent = 7.0f;
            l->cutoff = 0;
            l->constant = 1.0f;
            l->linear = 0;
            l->quadratic = 0;
            l->x = -0.6f;
            l->y = 6.0f;
            l->z = -15.1f;
            l->dirX = 0;
            l->dirY = 1.0f;
            l->dirZ = 0;
            l->ambientR = 40;
            l->ambientG = 40;
            l->ambientB = 40;
            l->diffuseR = 166;
            l->diffuseG = 156;
            l->diffuseB = 150;
            l->specularR = 128;
            l->specularG = 128;
            l->specularB = 128;
        }
    } else {
        Printf(g_logBuffer, 1024, "==== CarGet Spot Light Class 2 ====\n");
        if (idx == 0) {
            l->exponent = 6.0f;
            l->cutoff = 0;
            l->constant = 1.0f;
            l->linear = 0;
            l->quadratic = 0;
            l->x = -0.0f;
            l->y = 6.0f;
            l->z = -9.0f;
            l->dirX = 0;
            l->dirY = 1.0f;
            l->dirZ = 0;
            l->ambientR = 60;
            l->ambientG = 50;
            l->ambientB = 60;
            l->diffuseR = 166;
            l->diffuseG = 156;
            l->diffuseB = 150;
            l->specularR = 128;
            l->specularG = 128;
            l->specularB = 128;
        } else {
            l->exponent = 1.0f;
            l->cutoff = 0;
            l->constant = 1.0f;
            l->linear = 0;
            l->quadratic = 0;
            l->x = -0.6f;
            l->y = 6.0f;
            l->z = -19.1f;
            l->dirX = 0;
            l->dirY = 1.0f;
            l->dirZ = 0;
            l->ambientR = 60;
            l->ambientG = 60;
            l->ambientB = 60;
            l->diffuseR = 166;
            l->diffuseG = 156;
            l->diffuseB = 150;
            l->specularR = 128;
            l->specularG = 128;
            l->specularB = 128;
        }
    }
}

/* @implements 0x0e66cc us SendSpotLight
   WHAT IT DOES: Sets light number idx up on the graphics engine from a light record: its
   position (scaled by 1000 and, when a matrix is given, transformed by it), its spot angles,
   its direction (normalised, and turned by the matrix) and its three colours. */
extern "C" void SendSpotLight(Light *l, int idx, Matrix *m)
{
    Vec4 d;
    Vec4 e;

    d.x = l->x * 1000.0f;
    d.y = l->y * 1000.0f;
    d.z = l->z * 1000.0f;
    d.w = 0;
    e.x = l->dirX;
    e.y = l->dirY;
    e.z = l->dirZ;
    e.w = 0;
    Vec3Normalize(&e, &e);
    if (m) {
        PushTransform();
        LoadTransform(m);
        Vec3Project(&d, &d);
        Vec3TransformDirection(&e, &e);
        PopTransform();
    }
    GuLight(idx, 2, 6, &d);
    GuLightSpot(idx, l->exponent, l->cutoff, &e);
    GuLightAtt(idx, l->constant, l->linear, l->quadratic);
    GuLightColor(idx, 1, l->ambientR | l->ambientG << 8 | l->ambientB << 16);
    GuLightColor(idx, 2, l->diffuseR | l->diffuseG << 8 | l->diffuseB << 16);
    GuLightColor(idx, 4, l->specularR | l->specularG << 8 | l->specularB << 16);
}
