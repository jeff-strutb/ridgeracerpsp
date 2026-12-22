/* The race sequence's common part (retail 0x0ea8b4 to 0x0ec254): the state every race sequence
   (normal circuit, time attack, network) shares. It records the race's car list and number,
   reads the sequence number from the race table, registers every car with the race's car
   manager (g_carManager) and its fade, sets up the small race texture, and steps the per-frame
   draw of the race view and the two blinking flags (g_overlayHideMode, g_overlayPeek) that drive the 2D
   overlay's blink. */

#include <string.h>

struct Matrix;
void BeginCallList();
void EndCallList();
void StoreTransform(Matrix *);
void PushTransform();
void PopTransform();
unsigned int * PutViewport(int, int, int, int, unsigned int *);

namespace DB {
class CDataBase {
public:
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    char *Lookup(const char *key, int add, int *names, unsigned int n);
};
}

struct View;
/* The fade sequence (FadeSequence.cpp). */
class CFadeSequence {
public:
    void Begin();
    void Step();
    unsigned int *Draw(View *v, unsigned int *p);
    void End();
    void Set(int s, float level)
    {
        lastState = state;
        state = s;
        tintLevel = level;
    }

    int m0;
    int state;
    int lastState;
    float m12;
    float tintLevel;
};
extern "C" CFadeSequence g_fadeSequence;

/* The race's car manager (its own object file, 0x0ca814..). */
class CCarManager {
public:
    int Allocate(int n) __asm__("CarListAllocate");
    void Free() __asm__("CarListFree");
    void Set(int i, void *a, int kind, void *b) __asm__("CarListSet");
    void StepCarLights(View *view) __asm__("_ZN11CCarManager13StepCarLightsEP9CarSwitch");
    void SortCars();
    unsigned int *DrawCars(int flags, View *view, unsigned int *dl);
    unsigned int *CarManagerDrawSubScreenCars(View *view, unsigned int *dl);
    unsigned int *CarManagerDrawNames(int flags, View *view, unsigned int *dl);
};
extern "C" CCarManager g_carManager;

/* The 2D overlay of the race (Race2DBase.cpp). */
class CRace2DBase {
public:
    virtual ~CRace2DBase() {}
    virtual int CRace2DBase8f_089464(int a, int b);
    virtual void v3() = 0;
    virtual void v4() = 0;
    virtual void v5() = 0;
};
extern CRace2DBase *g_currentOverlay;

/* The part of the main loop job read here (as in SequenceStandard.cpp). */
struct MainLoopJobView {
    char m0[11];
    bool pauseMenuOpen;
    bool paused;
    bool Paused() { return pauseMenuOpen || paused; }
};
extern MainLoopJobView *g_mainLoopJob;

/* The race table (CTable) and the race being set up. */
struct CTable;
extern CTable g_raceDataBase;
extern unsigned char g_cellCopy[];
extern const int s_cellSize[];
struct RaceInfo {
    char *sequence;
    char m4[16];
    int replay;
};
extern RaceInfo *g_raceInfo;

/* The race's per-car records (1280 bytes each). */
struct CarSlot {
    char m0[1236];
    void *car;
    char m1240[40];
};
struct CarSlots {
    CarSlot slot[8];
};
extern CarSlots *g_raceCarRecords;

/* A car of the race. */
struct Car {
    char m0[80];
    int kind;
    char m84[110 - 84];
};

/* The cars of a sequence. */
struct CarList {
    char m0[12];
    int nplayers;
    int nrivals;
    char m20[12];
    char **cars;
};

unsigned int GetDepthBufferOffset(void);
void *AddVramTexture(unsigned int fmt, int w, int h, unsigned int ofs, int id);
extern "C" int ReleaseTexture(int id);

extern "C" int g_defaultLens;
extern "C" int g_secondViewInUse;
extern "C" int g_raceMirrored;
extern "C" int g_showRivalNames;
extern void *g_raceSequenceObject;
extern int g_raceMirroredCopy;
extern "C" int g_raceTextureFormat;
extern "C" int g_raceTextureId;
extern "C" int g_raceTextureOffset;
extern "C" int g_raceTextureDepth;
extern "C" signed char g_viewsStepped;
extern "C" signed char g_overlayHideMode;
extern "C" signed char g_overlayPeek;
extern "C" unsigned char g_overlayPeekFrames;

void SetUpRaceTexture(void);
void ReleaseRaceTexture(void);

/* The course lighting the map manager holds (at +12512), as in RcoViewer.cpp. */
struct LightSetup {
    char p0[16];
    float c1[3];
    char p28[20];
    float dir[3];
    char p60[20];
    float c2[3];
    char p92[20];
    float c4[3];
    char p124[20];
    float specularPower;
    float m148;
    char p152[80];
    int fogColour;
    float fogNear;
    float fogFar;
    char p244[248];
    int frame;
    float time;
};

/* The map manager, as far as the race view draw uses it. */
struct MapMgr {
    char p0[12248];
    int length;
    char p12252[260];
    LightSetup light;
};
extern MapMgr g_mapManager;

/* One view of the race (752 bytes). */
struct View {
    View() {}
    float eyeX __attribute__((aligned(16)));  /* camera position */
    float eyeY, eyeZ;
    char m12[276];
    char view[192];         /* the view's camera matrix */
    float halfFov;             /* lens angle */
    float aspect;             /* aspect */
    float nearDistance;             /* near */
    float farDistance;             /* far */
    float lensScale;             /* lens scale */
    int widthSign;
    int width;
    int height;
    int screenX;
    int screenY;
    float halfWidth;
    float halfHeight;
    char m528[80];
    float angleX, angleY, angleZ; /* camera angles */
    char m620[40];
    int cameraMode;
    int cameraCut;
    int lens;
    int firstPerson;
    char m676[12];
    float keptX, keptY, keptZ; /* camera target */
    char m700[4];
    float coursePos;
    char m708[40];

    /* The picture size settings for a w by h picture centred at (2048, 2048). */
    void SetScreen(int w, int h, float half)
    {
        screenX = 2048;
        screenY = 2048;
        width = widthSign * w;
        halfWidth = w * half;
        height = h;
        halfHeight = h * half;
    }
};

/* The race effects (RaceEffects.cpp). */
class CRaceEffects {
public:
    void DrawSkidMarks(View *view);
    void StepFrame();
    void DrawView(View *view);
};
extern "C" CRaceEffects g_raceEffects;

/* The car job controller (CarJobCtrl.cpp). */
struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

/* A colour word and its bytes. */
struct Col {
    union {
        unsigned int w;
        unsigned char b[4];
    };
    Col() {}
    Col(const Col &o) { w = o.w; }
    Col &operator=(const Col &o)
    {
        w = o.w;
        return *this;
    }
    void SetAlpha(unsigned char a) { b[3] = a; }
};

/* The part of the car model (at +288 of the car's model) the race view sets up: the light
   colour, the two light directions and their colours, and the shadow flag. */
struct ModelLight {
    char m0[1624];
    unsigned int col;       /* 1624 */
    char m1628[20];
    Vec4 dir[2];            /* 1648 */
    unsigned int c1[2];     /* 1680 */
    unsigned int c0[2];     /* 1688 */
    unsigned int c2[2];     /* 1696 */
    char m1704[2];
    unsigned char shadow;   /* 1706 */
    void SetShadow(int s) { shadow = s; }
};

struct RaceCar;
/* The car's model (CarModel.cpp). */
class CCarModel {
public:
    void PlaceModelFromCar(RaceCar *s, void *world, Vec4 *p, Vec4 *v, void *c) __asm__("PlaceModelFromCar");
    void SetTexture(int tex);
    char m0[288];
    ModelLight light;
};

struct RaceCar {
    char m0[80];
    int carType;
    bool IsFirstKind() { int kind = carType; return kind & 1; }
    char m84[26];
    char playerName[18];
    int hidden;
    char m132[12];
    float posX;
    float posY;
    float posZ;
    char m156[1792 - 156];
    float fadeLevel;
    int jumpEvent;
    char m1800[2100 - 1800];
    float groundClearance;
    char m2104[4];
    int boostState;
    char m2112[16];
    Vec4 direction;
    float courseDistance;
    char m2148[44];
    float upX;
    float upY;
    float upZ;
    char m2204[3040 - 2204];
    CCarModel model;
};
class CCarJobCtrl {
public:
    RaceCar *GetMyCar(int i) __asm__("_ZN14CCarJobCtrlPSP8GetMyCarEi");
    char m0[12];
    int nplayers;
    int nrivals;
    char m20[12];
    char **cars;
};

/* The course light on the cars (MapLight.cpp): two lights, each with a colour in the three
   lists and a direction. */
struct MapLight {
    char m0[48];
    char hasShadow;
    char hasLight;
    char m50[2];
    Col c0[2];              /* 52 */
    Col c1[2];              /* 60 */
    Col c2[2];              /* 68 */
    unsigned int colour;
    const Col &C0(int i) { return c0[i]; }
    const Col &C1(int i) { return c1[i]; }
    Vec4 lightDirs[2];
    Vec4 shadowDir;
    int activeLights;
};
extern MapLight g_mapLight;
extern "C" void LightCar(MapLight *l, Vec4 *pos, int max, float dir);
void StepWheelEffects(RaceCar *c, int idx, unsigned int col, int all);



unsigned int *NextCallListStart(void);
void CloseCallList(unsigned int *p);
extern "C" void GuSpecular(float power);
extern "C" void GuLightMode(int mode);
extern "C" void GuLightColor(int light, int what, int color);
extern "C" void GuLight(int light, int type, int parts, const float *v);
extern "C" void GuDisable(int state);
extern "C" void GuFog(int a, float b, float c);

/* The camera and matrix helpers (Transform.cpp and others). */
struct Matrix {
    float m[16];
} __attribute__((aligned(16)));
void SetIdentityTransform(void);
void *WrapAngle(float *p);
extern "C" void RotateY(float a);
extern "C" void RotateX(float a);
extern "C" void RotateZ(float a);
extern "C" void SetTranslation(float x, float y, float z);
extern "C" void InvertTransform(void);
void ViewSetView(View *v, Matrix *m) __asm__("_ZN5CView7SetView");
extern "C" void MapManager6Update(MapMgr *mm, int a, View *v);
void UpdateMapLight(LightSetup *ls, float a, float b) __asm__("_ZN3Map7CMapEnv6Update");

/* The pad state. */
struct Pad {
    int buttons;
    int m4;
    int pressed;
};
extern Pad g_padReader;
extern int g_courseDrawMirrored;

/* Sets the camera of a view on the graphics engine and works out its matrix. */
static inline void Camera(View *v, Matrix *m)
{
    PushTransform();
    SetIdentityTransform();
    float rz = v->angleY;
    WrapAngle(&rz);
    RotateY(rz);
    float ry = v->angleX;
    WrapAngle(&ry);
    RotateX(ry);
    float rx = v->angleZ;
    WrapAngle(&rx);
    RotateZ(rx);
    SetTranslation(v->eyeX, v->eyeY, v->eyeZ);
    InvertTransform();
    StoreTransform(m);
    PopTransform();
    ViewSetView(v, m);
}

/* The 2D drawing helpers (GraphicsDraw.cpp). */
struct Pos16 {
    unsigned short x, y, z;
};
void SetClearDepth(int depth) __asm__("_Z13SetClearDeptht");
unsigned int *WriteClearCommands(int flags, unsigned int *p);
void DrawRect2D(const Pos16 *v, unsigned int color);
unsigned int *PutCameraViewport(View *v, unsigned int *p) __asm__("_ZN5CView11PutViewport");
float TanRational(float x);
void SetClipPush(float a);
unsigned int *WriteSetTarget(int psm, unsigned int width, int height, unsigned int fbp, void *zbp);
void WriteResetTarget(unsigned int *p);

/* The sub screen's frame: its size and position and its depth. */
struct SubScreen {
    char m0[12];
    int w;
    int h;
    int y;
    char m24[24];
    int depth;
    char m52[12];
    float fov;
    float textureNear;
    float textureFar;
    float textureClipPush;
};
extern SubScreen g_mapReflect;
extern int g_subScreenBorderRed;
extern int g_subScreenBorderGreen;
extern int g_subScreenBorderBlue;
extern unsigned short g_subScreenBorderWidth;

/* The map's scissor words for the sub screen. */
struct MapScissor {
    char m0[16];
    unsigned int topLeft;
    unsigned int bottomRight;
    unsigned int region;
    unsigned int TopLeft() const { return topLeft; }
    unsigned int BottomRight() const { return bottomRight; }
    unsigned int Region() const { return region; }
};
unsigned int *PutView(View *view, unsigned int *p) __asm__("_ZN5CView3Put");
extern "C" unsigned int *MapManager4Draw(MapMgr *mm, int a, View *v, unsigned int *p);
extern "C" int SecondViewInUse(void);
void DrawSubScreen(View *v2, View *v, int a);
void DrawRaceTexture(View *v, RaceCar *car);

/* @implements 0x0ea8b4 us _Z9StepViewsiP4ViewS0_i
   WHAT IT DOES: Steps the race views for a frame. Unless the game is paused it steps the
   course lighting's frame counter and time. Records whether the second view is in use and
   whether the first one is the main view; when the race is the second one both views get
   the full 480x272 picture settings. Sets the second view's camera (while the fade allows)
   and the first one's, steps the car manager, the course lighting, the map, the fade and
   the race effects with them; then steps the blink flags from the pad: on a press of the
   view button the blink mode cycles (two modes in a race of the sequence, three when the
   main view is shown, else two), and while the button is held with the blink on the hold
   counter runs up to 21 frames before the second flag is set. Sets the first blink flag. */
void StepViews(int a, View *v, View *v2, int n)
{
    if (!g_mainLoopJob->Paused()) {
        g_mapManager.light.frame++;
        g_mapManager.light.time += 1.0f;
    }
    g_secondViewInUse = v2->cameraMode != -1;
    g_defaultLens = v->lens == 0;
    if (g_raceMirrored) {
        g_courseDrawMirrored = 1;
        v2->widthSign = -1;
        v->widthSign = -1;
        v->SetScreen(480, 272, 0.5f);
    } else {
        g_courseDrawMirrored = 0;
    }
    Matrix m;
    if (SecondViewInUse() && v2) {
        Camera(v2, &m);
        MapManager6Update(&g_mapManager, 1, v2);
    }
    MapMgr *mm = &g_mapManager;
    Camera(v, &m);
    g_carManager.StepCarLights(v);
    UpdateMapLight(&mm->light, v->coursePos, mm->length);
    MapManager6Update(mm, 0, v);
    g_fadeSequence.Step();
    g_raceEffects.StepFrame();
    int btn = g_padReader.buttons;
    if (g_padReader.pressed & 1) {
        if (g_raceInfo->replay) {
            g_overlayHideMode = (g_overlayHideMode + 1) % 2;
        } else if (g_defaultLens) {
            g_overlayHideMode = (g_overlayHideMode + 1) % 3;
        } else {
            if (g_overlayHideMode > 1)
                g_overlayHideMode = 1;
            g_overlayHideMode = (g_overlayHideMode + 1) % 2;
        }
    }
    if ((btn & 0xe0) == 0x40 && g_overlayHideMode) {
        if (g_overlayPeekFrames > 20) {
            g_overlayPeek = 1;
        } else {
            g_overlayPeekFrames++;
            g_overlayPeek = 0;
        }
    } else {
        g_overlayPeek = 0;
        g_overlayPeekFrames = 0;
    }
    g_viewsStepped = 1;
}

/* @implements 0x0eac84 us RaceCommonReturnZero
   WHAT IT DOES: Returns 0. */
int RaceCommonReturnZero(void)
{
    return 0;
}

/* @implements 0x0eac8c us RaceCommonEmptyHook
   WHAT IT DOES: Does nothing. */
void RaceCommonEmptyHook(void)
{
}

/* @implements 0x0eac94 us _Z14GetRaceTexturev
   WHAT IT DOES: Returns the id of the race's small texture. */
int GetRaceTexture(void)
{
    return g_raceTextureId;
}

/* The kind the car manager registers a car under: 0 for the player kinds 1 and 0x1001, 2 for
   0x8001 and 1 for every other. */
static inline int rcm01ManagerKind(const RaceCar *car)
{
    int type = car->carType;
    int kind = 0;
    if (type != 1) {
        bool ordinary = true;
        if (type == 0x8001)
            ordinary = false;
        if (type != 0x1001)
            kind = !ordinary ? 2 : 1;
    }
    return kind;
}

/* @draft 0x0eaca0 us _Z17BeginRaceSequenceP7CarListiPv
   WHAT IT DOES: Starts a race sequence: records the car list's number and the sequence
   object, starts the fade, sets up the race texture, reads the race's sequence number from the
   race table (type 3 is flagged), copies every car into the race's car records, registers the
   cars with the car manager (each with its kind: 0 for the player kinds 1 and 0x1001, 2 for
   0x8001, else 1), and clears the blink flags.
   The copy in the try block leaves no code but keeps the instructions in their blocks.
   REMAINING DIFFERENCE: 2 of 119 words: the constants 0x1001 and 0x8001 are lifted out of the car
   loop in the order they are met; retail meets 0x1001 first and still works the test against
   0x8001 out above that branch. A flag for each kind, 0x1001's first, gives retail's order but
   swaps the two registers: retail's go with a 0x8001 test that stood below the branch until the
   registers were weighed. */
void BeginRaceSequence(CarList *list, int number, void *seq)
{
    g_raceMirroredCopy = number;
    g_secondViewInUse = 1;
    g_raceSequenceObject = seq;
    g_defaultLens = 1;
    g_raceMirrored = number;
    g_fadeSequence.Begin();
    SetUpRaceTexture();
    char *f = ((DB::CDataBase *)&g_raceDataBase)->Get("SequenceNumber", g_raceInfo->sequence, 0, 0);
    int size = s_cellSize[1];
    try {
        memcpy(g_cellCopy, f, size);
    } catch (...) {
        throw;
    }
    g_showRivalNames = g_cellCopy[0] == 3;
    for (int j = 0; j < list->nplayers + list->nrivals; j++)
        g_raceCarRecords->slot[j].car = list->cars[j];
    g_carManager.Allocate(list->nplayers + list->nrivals);
    for (int i = 0; i < list->nplayers + list->nrivals; i++) {
        RaceCar *car = (RaceCar *)list->cars[i];
        car->model.light.col = 0xff000000;
        CCarModel *model = &car->model;
        g_carManager.Set(i, model, rcm01ManagerKind(car), car->playerName);
    }
    g_viewsStepped = 0;
    g_overlayHideMode = 0;
    g_overlayPeek = 0;
    g_overlayPeekFrames = 0;
}

/* @implements 0x0eae7c us _Z15EndRaceSequencev
   WHAT IT DOES: Ends a race sequence: ends the fade, releases the car manager's cars and the
   race texture. */
void EndRaceSequence(void)
{
    g_fadeSequence.End();
    g_carManager.Free();
    ReleaseRaceTexture();
}

/* A colour word that is copied as one word, with its bytes. */
struct rcm01Colour {
    union {
        unsigned int w;
        unsigned char b[4];
    };
    unsigned char Red() const { return b[0]; }
    unsigned char Green() const { return b[1]; }
    unsigned char Blue() const { return b[2]; }
    void SetAlpha(unsigned char a) { b[3] = a; }
};

/* The course light's colours (at +48 of the light): two lights in each of three lists. */
struct rcm01LightColours {
    char hasShadow;
    char hasLight;
    char pad2[2];
    rcm01Colour c0[2];
    rcm01Colour c1[2];
    rcm01Colour c2[2];
    unsigned int C0(int i) const { return c0[i].w; }
    unsigned int C1(int i) const { return c1[i].w; }
} __attribute__((aligned(16)));

/* The picture size settings of a view for a w by h picture centred at (ox, oy). */
static inline void rcm01SetScreen(View *v, int w, int h, float half, int ox, int oy)
{
    v->screenX = ox;
    v->screenY = oy;
    v->width = v->widthSign * w;
    v->halfWidth = w * half;
    v->halfHeight = h * half;
    v->height = h;
}

/* @implements 0x0eaeb0 us _Z12DrawRaceCarsiP4ViewP11CCarJobCtrlP7RaceCar
   WHAT IT DOES: Sets the cars up for the view's draw: every car's model is stepped from the
   car (a hidden car without its matrices); a shown car is lit by the course light at its
   position, its light colour's alpha faded by its damage level, its light colours,
   directions and shadow flag copied onto the model, and (once the views have been stepped)
   its wheel effects run with the sum of the course's four light colours (clamped to 255).
   Then the car manager and the race effects are set up and the cars' display list is recorded
   after the six fixed state commands, with the flags 7 or 2 (0 for a replay view from
   outside) and a second pass when the race shows the rivals' names.
   HOW: the light is reached through one pointer up to the colour word and a second one taken
   inside the loop that copies it onto the model: the compiler then lifts the light's address
   out of both loops, as retail has it. The four colours are fetched as whole words, by index, from the
   light's colour block and summed byte by byte.
   WAITS: no
   entry: unused, the view, the car controller, unused; exit: nothing */
void DrawRaceCars(int a, View *v, CCarJobCtrl *ctrl, RaceCar *unused)
{
    for (int i = 0; i < ctrl->nplayers + ctrl->nrivals; i++) {
        RaceCar *car = (RaceCar *)ctrl->cars[i];
        CCarModel *model = &car->model;
        if (car->hidden) {
            model->PlaceModelFromCar(car, 0, 0, 0, 0);
        } else {
            MapLight *light = &g_mapLight;
            Vec4 pos = { car->posX, car->posY, car->posZ };
            LightCar(light, &pos, 0, car->courseDistance);
            Vec4 *q = &car->direction;
            Vec4 p = { q->x, q->w, q->y };
            Vec4 d = { car->upX, car->upY, car->upZ };
            model->PlaceModelFromCar(car, v->view, &p, &d, &light->shadowDir);
            rcm01Colour col;
            if (car->jumpEvent) {
                float t = 1.0f - car->groundClearance / 1000.0f;
                col.w = light->colour;
                if (t < 0.0f)
                    t = 0.0f;
                col.SetAlpha((unsigned int)(col.b[3] * t));
            } else {
                col.w = light->colour;
            }
            ModelLight *ml = &model->light;
            ml->col = col.w;
            model->SetTexture(GetRaceTexture());
            for (int k = 0; k < 2; k++) {
                const MapLight *l = &g_mapLight;
                ml->c1[k] = (l->c1 + k)->w;
                ml->c0[k] = (l->c0 + k)->w;
                ml->c2[k] = (l->c2 + k)->w;
                (ml->dir + k)->x = (l->lightDirs + k)->x;
                (ml->dir + k)->y = (l->lightDirs + k)->y;
                (ml->dir + k)->z = (l->lightDirs + k)->z;
            }
            ml->SetShadow(g_mapLight.activeLights);
            if (g_viewsStepped) {
                const rcm01LightColours *lc = (const rcm01LightColours *)&g_mapLight.hasShadow;
                rcm01Colour first, second, third, fourth;
                first.w = lc->C0(0);
                second.w = lc->C0(1);
                third.w = lc->C1(0);
                fourth.w = lc->C1(1);
                int red = first.Red() + second.Red() + third.Red() + fourth.Red();
                int green = first.Green() + second.Green() + third.Green() + fourth.Green();
                int blue = first.Blue() + second.Blue() + third.Blue() + fourth.Blue();
                if (red > 255)
                    red = 255;
                if (green > 255)
                    green = 255;
                if (blue > 255)
                    blue = 255;
                int all = 1;
                if (g_defaultLens)
                    all = !car->IsFirstKind();
                StepWheelEffects(car, i, blue << 16 | green << 8 | red, all);
            }
        }
    }
    g_carManager.SortCars();
    g_raceEffects.DrawSkidMarks(v);
    unsigned int *p = NextCallListStart();
    *p++ = 0x5d0000ff;
    *p++ = 0x5c000000;
    *p++ = 0x17000001;
    *p++ = 0x1a000000;
    *p++ = 0x1b000000;
    *p++ = 0x1f000001;
    int flags;
    if (g_raceInfo->replay) {
        flags = 0;
        if (v->firstPerson)
            flags = v->lens ? 2 : 7;
    } else {
        flags = !g_defaultLens ? 2 : 7;
    }
    p = g_carManager.DrawCars(flags, v, p);
    if (g_showRivalNames)
        p = g_carManager.CarManagerDrawNames(flags, v, p);
    CloseCallList(p);
}

/* @implements 0x0eb3a4 us _Z16SetUpRaceTexturev
   WHAT IT DOES: Sets up the race's small 64x64 texture in video memory at 0x1fe000. */
void SetUpRaceTexture(void)
{
    g_raceTextureFormat = 0;
    g_raceTextureId = 0x0a000200;
    g_raceTextureOffset = 0x1fe000;
    g_raceTextureDepth = GetDepthBufferOffset();
    AddVramTexture(g_raceTextureFormat, 64, 64, g_raceTextureOffset, g_raceTextureId);
}

/* @implements 0x0eb41c us _Z18ReleaseRaceTexturev
   WHAT IT DOES: Releases the race's small texture. */
void ReleaseRaceTexture(void)
{
    ReleaseTexture(GetRaceTexture());
}

/* @implements 0x0eb6b8 us _Z15DrawRaceTextureP4ViewP7RaceCar
   WHAT IT DOES: Draws the small race texture (the rear view): a copy of the view gets the
   sub screen's lens (angle in degrees, near and far scaled by 1000), a 64x64 picture
   (flipped when the race is mirrored) centred at (1840, 1944), the car's position (the
   view's own when it is the main view), its position as the target and the view's angles
   turned round; its camera is set and the map's pass 2 recorded into the small texture.
   HOW: once the picture is set the sub screen is read through a pointer.
   WAITS: no
   entry: the view, the player's car; exit: nothing */
void DrawRaceTexture(View *v, RaceCar *car)
{
    View lv = *v;
    lv.aspect = 1.0f;
    float fov = g_mapReflect.fov / 180.0f * 3.14159f * 0.5f;
    lv.halfFov = fov;
    lv.lensScale = 1.0f / TanRational(fov);
    if (g_raceMirrored)
        rcm01SetScreen(&lv, -64, 64, 0.5f, 1840, 1944);
    else
        rcm01SetScreen(&lv, 64, 64, 0.5f, 1840, 1944);
    SubScreen *sub = &g_mapReflect;
    lv.nearDistance = sub->textureNear * 1000.0f;
    lv.farDistance = sub->textureFar * 1000.0f;
    SetClipPush(sub->textureClipPush);
    if (!g_defaultLens) {
        lv.eyeX = car->posX;
        lv.eyeY = car->posY;
        lv.eyeZ = car->posZ;
    } else {
        lv.eyeX = v->eyeX;
        lv.eyeY = v->eyeY;
        lv.eyeZ = v->eyeZ;
    }
    lv.keptX = lv.eyeX;
    lv.keptY = lv.eyeY;
    lv.keptZ = lv.eyeZ;
    lv.angleX = -v->angleX;
    lv.angleY = v->angleY + 3.14159f;
    lv.angleZ = v->angleZ;
    Matrix m;
    Camera(&lv, &m);
    unsigned int *p = WriteSetTarget(g_raceTextureFormat, 64, 64, g_raceTextureOffset, (void *)g_raceTextureDepth);
    *p++ = 0x9b000001;
    *p++ = 0x18000000;
    *p++ = 0x19000000;
    *p++ = 0x1a000000;
    *p++ = 0x1b000000;
    p = PutView(&lv, p);
    SetClearDepth(0);
    p = WriteClearCommands(4, p);
    MapMgr *mm = &g_mapManager;
    MapManager6Update(mm, 2, &lv);
    p = MapManager4Draw(mm, 2, &lv, p);
    p = WriteClearCommands(4, p);
    WriteResetTarget(p);
}

/* A colour from three floats in 0..1 as packed bytes (red lowest). */
static inline int Pack(const float *c)
{
    return (int)(c[0] * 255.0f) | (int)(c[1] * 255.0f) << 8 | (int)(c[2] * 255.0f) << 16;
}

/* Writes the two scissor commands of the rectangle from (left, top) to (right, bottom). */
#define RCM01_SCISSOR(p, left, top, right, bottom)  \
    {                                               \
        int x0 = (left), y0 = (top);                \
        int x1 = (right), y1 = (bottom);            \
        *(p)++ = x0 | y0 << 10 | 0xd4000000;        \
        *(p)++ = x1 | y1 << 10 | 0xd5000000;        \
    }

/* @implements 0x0eb440 us _Z13DrawSubScreenP4ViewS0_i
   WHAT IT DOES: Draws the sub screen (the second view) in its frame: a border rectangle in
   the border colour around the frame (centred on x 240), then the frame's scissor and the
   map's scissor words, the depth, the second view, the map's pass 1 and the cars' sub
   screen pass between the two second-race commands, the full screen scissor again and the
   first view's closing pass.
   HOW: the rectangle is two points with their values given at the declaration. Both scissors are
   written by one macro from their two corners, so the full screen's words are formed again. */
void DrawSubScreen(View *v2, View *v, int unused)
{
    SubScreen *f = &g_mapReflect;
    unsigned int cmd = 0x9b000000;
    MapMgr *mm = &g_mapManager;
    int centre = 240;
    BeginCallList();
    int w = f->w;
    int y = f->y;
    int h = f->h;
    int left = centre - w / 2;
    int right = left + w;
    int bottom = y + h;
    GuDisable(1);
    GuDisable(4);
    unsigned int col = g_subScreenBorderBlue << 16 | g_subScreenBorderGreen << 8 | g_subScreenBorderRed | 0xff000000;
    int border = g_subScreenBorderWidth;
    Pos16 r[2] = { { left - border, y - border, 0 }, { border + right + 1, border + bottom + 1, 0 } };
    DrawRect2D(r, col);
    EndCallList();
    unsigned int *p = NextCallListStart();
    int x = centre - f->w / 2;
    RCM01_SCISSOR(p, x, f->y, x + f->w, f->y + f->h)
    const MapScissor *ms = (const MapScissor *)&mm->light.p244[0];
    *p++ = ms->Region();
    *p++ = ms->TopLeft();
    *p++ = ms->BottomRight();
    SetClearDepth(f->depth);
    p = WriteClearCommands(5, p);
    SetClearDepth(0);
    p = PutView(v2, p);
    p = MapManager4Draw(mm, 1, v2, p);
    *p++ = (g_raceMirrored != 0) | cmd;
    p = g_carManager.CarManagerDrawSubScreenCars(v2, p);
    int plain = g_raceMirrored == 0;
    *p++ = plain | cmd;
    RCM01_SCISSOR(p, 0, 0, 480, 272)
    p = PutCameraViewport(v, p);
    CloseCallList(p);
}

/* @implements 0x0eba3c us _Z12DrawRaceViewiP4ViewS0_P11CCarJobCtrlP7RaceCar
   WHAT IT DOES: Draws the race view of one player for a frame (the car is looked up from the
   car controller when none is given): steps the view with the car, then twice (the map's
   pass 0, then after the view's own draw its pass 4) sets the graphics engine's three lights
   from the course lighting, records the view and the course map's display list (with a
   closing command when the race is the second one); then the race effects (unless the view
   is in mode 0x20003), the second view's overlay while the fade allows it, sets the fade's
   state from the car (cleared when the race has none) and records the fade pass, closing it
   with the full screen copy when the race is the second one. Clears the first blink flag.
   Each pass's display list pointer is its own variable (one shared variable is allocated to
   a2, the fade pass's register, instead of a1).
   The second pass reads the two fog floats into locals before the call: ls is dead after that
   call, and with the three loads written as call arguments the fogFar load (the last use of ls)
   was issued first by sched1's register weight; reading fogNear and fogFar first leaves the integer
   fogColour load as the last use, as in retail (-da 22.sched). */
void DrawRaceView(int a, View *v, View *v2, CCarJobCtrl *ctrl, RaceCar *car)
{
    if (!car)
        car = ctrl->GetMyCar(a);
    DrawRaceTexture(v, car);
    BeginCallList();
    MapMgr *mm = &g_mapManager;
    LightSetup *ls = &mm->light;
    float *c4 = ls->c4;
    float *dir = ls->dir;
    float *c1 = ls->c1;
    float *c2 = ls->c2;
    GuSpecular(ls->specularPower);
    GuLightMode(1);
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
    GuFog(ls->fogColour, ls->fogNear, ls->fogFar);
    EndCallList();
    unsigned int *p = NextCallListStart();
    p = PutView(v, p);
    p = MapManager4Draw(mm, 0, v, p);
    if (g_raceMirrored)
        *p++ = 0x9b000000;
    CloseCallList(p);

    DrawRaceCars(a, v, ctrl, car);

    BeginCallList();
    GuSpecular(ls->specularPower);
    GuLightMode(1);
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
    float fogNear = ls->fogNear;
    float fogFar = ls->fogFar;
    GuFog(ls->fogColour, fogNear, fogFar);
    EndCallList();
    unsigned int *q = NextCallListStart();
    q = PutView(v, q);
    q = MapManager4Draw(mm, 4, v, q);
    if (g_raceMirrored)
        *q++ = 0x9b000000;
    CloseCallList(q);

    if (v->cameraMode != 0x20003)
        g_raceEffects.DrawView(v);
    if (SecondViewInUse() && ((g_defaultLens != 0) & (v2 != 0))) {
        if (g_overlayHideMode != 2)
            DrawSubScreen(v2, v, 0);
    }
    if (g_raceInfo->replay)
        g_fadeSequence.Set(0, 0.0f);
    else
        g_fadeSequence.Set(car->boostState, car->fadeLevel);
    unsigned int *r = NextCallListStart();
    r = g_fadeSequence.Draw(v, r);
    if (g_raceMirrored) {
        *r++ = 0x9b000001;
        r = PutViewport(2048, 2048, 480, 272, r);
    } else {
        *r++ = 0x9b000000;
    }
    CloseCallList(r);
    g_viewsStepped = 0;
}

/* @implements 0x0ec1cc us _Z15DrawRaceOverlayv
   WHAT IT DOES: Draws the race's 2D overlay: its first pass always, its second pass unless
   the game is running normally with the blink on and its second flag off. */
void DrawRaceOverlay(void)
{
    g_currentOverlay->v4();
    if (g_mainLoopJob->pauseMenuOpen || g_mainLoopJob->paused || !g_overlayHideMode || g_overlayPeek)
        g_currentOverlay->v5();
}
