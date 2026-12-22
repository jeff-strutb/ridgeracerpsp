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
    int head, recs, nodes, tab, clearedAtStart20, frame;
    float time;             /* +28: the time asked for, at most the last key's */
    int clearedAtStart32;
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

/* The car model's header (CModelHeader in CarModel.cpp), as far as the viewer reads it: the
   heights of the front and rear axles, which are the wheels' radii. */
struct Lens {
    char p0[52];
    float frontY;
    char p56[8];
    float rearY;
};

/* The scene object the viewer owns (2736 bytes). */
struct Scene {
    Vec4 pos;
    Vec4 rot;
    char p32[192];
    float wheelRot0X;
    char p228[12];
    float wheelRot1X;
    char p244[12];
    float wheelRot2X;
    char p260[12];
    float wheelRot3X;
    char p276[12];
    Lens *data;
    int list;
    int texSet;
    int texture;
    char p304[64];
    Matrix inverse;
    char p432[1504];
    Vec4 light;
    char p1952[16];
    int lightAmbient;
    char p1972[4];
    int lightDiffuse;
    char p1980[4];
    int lightSpecular;
    char p1988[6];
    unsigned char lights;
    char p1995[731];
    unsigned char detail;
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
   scene with (red, green and blue in x, y and z), the light direction and the light class. */
struct LightSetup {
    char p0[16];
    Vec4 c1;
    Vec4 c0;
    Vec4 dir;
    char p64[16];
    Vec4 c2;
    Vec4 c3;
    Vec4 c4;
    Vec4 c5;
    float specularPower;
    float carSpecularPower;
    char p152[80];
    int fogColour;
    float fogNear;
    float fogFar;
    char p244[136];
    int cls;
    float tireRot;
    char p388[104];
    int frame;
    float time;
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
    int widthSign;
    int w;                  /* 504: the picture and its centre on the screen */
    int h;
    int x;
    int y;
    float halfW;
    float halfH;
    float clipHalfWidth;
    float clipHalfHeight;
    char p536[32];
    int clearedAtReset568;
    int lapsDone;
    char p576[32];
    float rx, ry, rz;       /* 608 */
    char p620[36];
    int m656;
    char p660[4];
    int cameraCut;
    char p668[20];
    Vec4 lastPos;           /* 688: where the motion put the camera */
    float coursePos;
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
static inline void SetScreen(RcoViewer *v, float half)
{
    int h = 272, w = 480;

    v->w = v->widthSign * w;
    v->h = h;
    v->clipHalfWidth = 1400.0f;
    v->clipHalfHeight = 1400.0f;
    v->x = 2048;
    v->y = 2048;
    v->halfW = w * half;
    v->halfH = h * half;
}

/* @draft 0x0e5460 us _ZN9RcoViewerC2Ev
   WHAT IT DOES: The viewer at the start: a lens of 60 degrees with its scale, an aspect of
   1.7647, the near and far planes, a 480 by 272 picture and the camera at the origin; and the
   screen switched to the 32 bit format.
   DRAFT (both copies): see the complete-object copy. */
/* @draft 0x0e55c0 us _ZN9RcoViewerC1Ev
   WHAT IT DOES: The complete-object copy of the constructor.
   HOW: the lens (half the angle and the scale that goes with it) is set three times, after the
   origin, after the screen and after the second pair of planes. The angle and the zero are
   variables: the zero keeps a saved float register for the two groups of stores (without it
   the function is 12 bytes short); the other constants are literals where they are used,
   which gives retail's constant order. The aspect is a const
   declared ahead of the planes and stored after them.
   WAITS: no
   entry: a0 this; exit: none
   REMAINING DIFFERENCE: 6 words: 272 and 2048 in a2, a3 in retail, a3, a2 here: both have three
   uses, and 2048 lives shorter here (36 insns against 54), so it is given its register first. */
RcoViewer::RcoViewer()
{
    float angle = 1.0471967f;
    float zero = 0.0f;

    widthSign = 1;
    pos.x = zero;
    pos.y = zero;
    pos.z = zero;
    halfAngle = angle * 0.5f;
    scale = 1.0f / TanRational(halfAngle);

    const float ratio = 1.7647059f;

    zNear = 300.0f;
    zFar = 2000000.0f;
    aspect = ratio;
    SetScreen(this, 0.5f);
    halfAngle = angle * 0.5f;
    scale = 1.0f / TanRational(halfAngle);
    zNear = 300.0f;
    zFar = 3000000.0f;
    halfAngle = angle * 0.5f;
    scale = 1.0f / TanRational(halfAngle);
    rx = zero;
    ry = zero;
    rz = zero;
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
int _ZN9CCarModel10SetupModelEPviS0_i(Scene *s, void *a, int b, void *c, void *d);
void CCarModelC1Ev(void *p);
void MapManager12AllocateFree(MapMgr *mm, void *pack, int area);
void MapManager8AllocateE(MapMgr *mm, void *model, void *texMem, void *mapClip, void *event, void *envC,
              void *envD, void *motion, void *roadArea, void *danmen, void *runOffArea,
              void *runOffPoly, void *roadPoly, void *wallHit, void *lightPoint,
              void *shadePoly, int reverse);
void CourseAreas8f_0e1fc8(void *areas, void *road, int roadSize, void *danmen);
void PictureFadeStart(int a);
}

/* Creates a car model. */
static inline Scene *rco01NewScene()
{
    Scene *s = (Scene *)operator new(2736);

    CCarModelC1Ev(s);
    return s;
}

/* @implements 0x0e5760 us RcoViewerInit
   WHAT IT DOES: Initialises the viewer from an RTS file ("RCOViewerInit"): hands the course
   data (model, textures, clip, event, environment and motion data) to the map manager and
   sets up the course's collision areas, the camera at the origin, and creates the car model
   and loads it from the file (a message and abort when it is not an RTS file). Sets up the
   camera's and the car's motion, clears the wheel turn and the car's last place, searches the
   course data for the environment map texture address (the first entry of type 2 or 3),
   and sets both lights up from the course's light class.
   HOW: the search is three counted loops over the map's slots, their groups' items and the
   items' entries; the entry's type goes through a switch whose two cases (2 and 3) each take
   the address, and the entry loop ends once an address is found.
   WAITS: no
   entry: a0 v, a1 the car model, a2 its textures, a3 and up the course's files; exit: none
   With the two types tested by ifs that share one store (32 words), the step and the bound
   test of the entry loop move up into the loop's first block; retail keeps them at its end. */
extern "C" void RcoViewerInit(RcoViewer *v, void *p2, void *p3, void *p4, void *p5, void *p6,
                         void *p7, void *p8, void *p9, void *p10, void *p11, void *p12,
                         void *p13, void *p14, int p15, void *p16, void *p17, void *p18)
{
    MapMgr *mm = &g_mapManager;

    CourseAreas8f_0e1fc8(mm->areas, p13, p15, p14);
    MapManager12AllocateFree(mm, p6, 2);
    MapManager8AllocateE(mm, p5, p7, p8, p9, p10, p11, p12, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    RcoViewerResetCamera(v, v);
    v->scene = rco01NewScene();
    if (!LoadTexturesIntoArea(2, p3, 0)) {
        Printf(g_logBuffer, 1, "Error(RCOViewerInit) : This RTS File is not RTS file.\n");
        abort();
    }
    _ZN9CCarModel10SetupModelEPviS0_i(v->scene, p2, 2, p4, p18);
    v->scene->texSet = (int)p18;
    MotionClear(&v->camera, (int)p17);
    MotionClear(&v->car, (int)p16);
    v->wheelTurn0 = v->wheelTurn1 = 0;
    v->lastCarPos.x = v->lastCarPos.y = v->lastCarPos.z = 0;
    v->envMap = 0;

    Dir *d = &mm->dir;

    for (int i = 0; i < d->top->n; i++) {
        Grp *g = d->slots->s[i].g;

        for (int j = 0; j < g->n; j++) {
            Itm *it = g->i[j];

            for (unsigned long k = 0; k < it->n; k++) {
                Ent *e = it->e[k];

                if (e->type) {
                    switch (*e->type) {
                    case 2:
                        v->envMap = *e->tex;
                        break;
                    case 3:
                        v->envMap = *e->tex;
                        break;
                    }
                }
                if (v->envMap)
                    break;
            }
        }
    }
    Printf(g_logBuffer, 1024, "CarGet StaticEnvMap TexAddr : %p\n", v->envMap);
    PictureFadeStart(3);

    MapMgr *map = &g_mapManager;
    LightSetup *ls = &map->light;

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
    unsigned char paused;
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
static inline int Pack(const Vec4 *c)
{
    return (int)(c->x * 255.0f) | (int)(c->y * 255.0f) << 8 | (int)(c->z * 255.0f) << 16;
}

/* Adds the four dither matrix commands. Returns the next command slot. */
/* @implements 0x0e5a60 us RcoViewerDraw
   WHAT IT DOES: Draws the viewer for one frame (nothing when the main loop job is busy).
   Aims the camera at the first sprite source, fits the second one with the given size
   setting and puts its position and angles, the course's light direction and the course's
   three colours (packed as bytes) on the scene. Works out how far the second source moved
   since last frame and, when the course's tyre rotation setting is below the given size,
   turns the front and rear wheels by that distance over their two radii. Sets the turns of
   the scene's four wheels, draws it through the model code (the scene's byte flags set,
   the environment texture address passed on when found), then sets the graphics engine's
   three lights up from the course lighting and the viewer's two lights, records the course
   map's display list and the scene's two passes (the second one through the stencil end
   commands) and closes the list.
   HOW: the car's angles are read through a pointer of their own (car + 64), and the scene is
   read again into a second variable after the wheels are turned.
   The two wheel turns are worked out in the order they are used. The list pointer is one
   variable for the course map's list and the last one, so its last value is formed outside a0 and
   copied there. */
extern "C" void RcoViewerDraw(RcoViewer *v, float t)
{
    MapMgr *mm;
    Motion *b;
    Scene *sc;
    float k1, k2, d;
    Vec4 tmp;

    if (g_mainLoopJob->paused)
        return;
    mm = &g_mapManager;
    RcoViewerPlaceCamera(v, v, t);
    b = &v->car;
    b->wantedTime = t;
    MotionSeek(b);
    LightSetup *ls = &mm->light;
    Vec4 *dir = &ls->dir;
    sc = v->scene;
    Vec4 *bp = &v->car.pos;
    Vec4 *rp = &v->car.rot;
    Vec4 *lp = &sc->light;
    sc->lightAmbient = Pack(&ls->c0);
    sc->lightDiffuse = Pack(&ls->c3);
    sc->lightSpecular = Pack(&ls->c5);
    lp->x = dir->x;
    lp->y = dir->y;
    lp->z = dir->z;
    sc->pos = *bp;
    sc->rot = *rp;
    k2 = sc->data->frontY * 6.28318f;
    k1 = sc->data->rearY * 6.28318f;
    Vec3Sub(&tmp, bp, &v->lastCarPos);
    d = Vec3Length(&tmp);
    v->lastCarPos = *bp;
    if (ls->tireRot < t) {
        float turn0 = d / k2 * 3.14159f * 2.0f;
        float turn1 = d / k1 * 3.14159f * 2.0f;

        v->wheelTurn0 -= turn0;
        v->wheelTurn1 -= turn1;
    }

    Scene *model = v->scene;

    model->wheelRot0X = v->wheelTurn0;
    model->wheelRot1X = v->wheelTurn0;
    model->wheelRot2X = v->wheelTurn1;
    model->wheelRot3X = v->wheelTurn1;
    CarModelPlace(model, v->view);
    v->scene->detail = 0;
    v->scene->lights = 1;
    if (v->envMap)
        v->scene->texture = v->envMap;
    BeginCallList();
    _ZN5CView5Apply(v);
    GuSpecular(ls->specularPower);
    GuLightMode(1);
    Vec4 *c4 = &ls->c4;
    Vec4 *c1 = &ls->c1;
    Vec4 *c2 = &ls->c2;
    GuLightColor(0, 1, 0);
    GuLightColor(0, 2, 0);
    GuLightColor(0, 4, Pack(c4));
    GuLight(0, 0, 6, dir);
    GuLightColor(1, 1, Pack(c1));
    GuLightColor(1, 2, Pack(c2));
    GuLightColor(1, 4, 0);
    GuLight(1, 0, 2, dir);
    GuLightColor(2, 1, Pack(c1));
    GuLightColor(2, 2, Pack(c2));
    GuLightColor(2, 4, Pack(c4));
    GuLight(2, 0, 6, dir);
    GuDisable(11);
    GuDisable(12);
    GuDisable(13);
    GuDisable(14);
    SendSpotLight(&v->spot1, 3, 0);
    GuFog(ls->fogColour, ls->fogNear, ls->fogFar);
    EndCallList();
    mm->light.frame++;
    mm->light.time += 1.0f;
    MapManager6Update(mm, 0, v);
    unsigned int *dl = NextCallListStart();
    dl = MapManager4Draw(mm, 0, v, dl);
    CloseCallList(dl);
    BeginCallList();
    GuAmbient(0xff000000);
    GuSpecular(ls->carSpecularPower);
    SendSpotLight(&v->spot1, 2, &v->scene->inverse);
    SendSpotLight(&v->spot2, 3, &v->scene->inverse);
    GuEnable(11);
    GuEnable(10);
    GuDisable(12);
    GuEnable(13);
    GuEnable(14);
    EndCallList();
    unsigned int *r = WriteRenderState(NextCallListStart());
    v->scene->list = (int)r;
    CarModelStartAnimation(v->scene);
    unsigned int *p = WriteStencilEnd((unsigned int *)v->scene->list);
    p[0] = 0xe2001d0c;
    p[1] = 0xe300f3e2;
    p[2] = 0xe4000c1d;
    p[3] = 0xe500e2f3;
    dl = p + 4;
    CloseCallList(dl);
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
    v->clearedAtReset568 = 0;
    v->rx = z;
    v->ry = z;
    v->rz = z;
    v->lapsDone = 0;
    v->coursePos = z;
    v->cameraCut = 0;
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
    p->head = 0;
    p->recs = 0;
    p->nodes = 0;
    p->tab = 0;
    p->clearedAtStart20 = 0;
    p->frame = 0;
    p->time = 0;
    p->clearedAtStart32 = 0;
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

/* @implements 0x0e6474 us SetupSpotLight
   WHAT IT DOES: Sets up one of the viewer's two lights from the course's light class (1 or
   2): prints which class it is, then fills the light's spot position, direction, spot angles
   and colours with the preset for that class and for light number idx (0 or 1). */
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
