/* The map manager object file (retail 0x028f80 to 0x0299b0). One global map manager owns
   everything a loaded course needs: three course parts (one per drawing mode), the course
   event data, the motion and map class packs, the shading setup and a further two course
   systems. Allocate loads a course from its packs, Delete frees it again, and two entry points
   per frame update and draw the course part for the current mode. */

#include <string.h>

extern "C" {
int ErrorPrint(const char *fmt, ...);
int Printf(char *buf, int size, const char *fmt);
void PackInit(void *pack) __asm__("_ZN8PackFileC1Ev");
void PackAttach(void *pack, void *data) __asm__("_ZN8PackFile6AttachEPv");
int PackEntryCount(void *pack) __asm__("_ZN8PackFile13GetEntryCountEv");
int PackEntrySize(void *pack, int i) __asm__("_ZN8PackFile12GetEntrySizeEi");
void *PackEntryData(void *pack, int i) __asm__("_ZN8PackFile12GetEntryDataEi");
void InitTexture(void *data, int size, int area);
void FreeModel(void *data);
void FreeTexture(void *data);
void InitModel(void *data, void *pack);
void SetCurrentMotionId(int id);
int ReleaseTextureArea(int area);
void MapClipInit(void *part) __asm__("_ZN8CMapClipC1Ev");
void MapClipFree(void *part) __asm__("_ZN8CMapClipD1Ev");
void MapClipSetup(void *part, void *shade) __asm__("_ZN8CMapClip4Init");
void MapClipUpdate(void *part, void *view, void *setup) __asm__("_ZN8CMapClip6Update");
int MapClipDraw(void *part, void *view, int mode, int arg, int flag) __asm__("_ZN8CMapClip4Draw");
void CourseEventsSetup(void *event, int arg, void *pack) __asm__("_ZN12CourseEvents5Setup");
void EventListInit(void *shade);
void ResetEventList(void *shade);
void StartCourseEvents(int arg, int b);
void AllocEventList(void *shade, int b);
void FreeEventList(void *shade);
void StopCourseEvents(void);
void BeginEventFrame(void *view, void *shade, int mode);
void UpdateCourseEvents(int a, void *view, void *setup);
void StepEventList(void *shade, int a, void *view, void *setup);
void RestartEventList(void *shade, void *view);
void ResetCourseEventCameraCuts(void);
void MapEnvInit(void *p) __asm__("_ZN3Map7CMapEnvC1Ev");
void MapEnvDestroy(void *p) __asm__("_ZN3Map7CMapEnvD1Ev");
void MapEnvFree(void *p) __asm__("_ZN3Map7CMapEnv4Free");
void MapEnvLoad(void *p, int a, int b, int c, int d) __asm__("_ZN3Map7CMapEnv4Load");
void ExcelDataInit(void *p) __asm__("_ZN3Map10CExcelDataC1Ev");
void ExcelDataFree(void *p) __asm__("_ZN3Map10CExcelDataD1Ev");
void ExcelDataSet(void *p, int a) __asm__("_ZN3Map10CExcelData3Set");
void SetClipPlanes(void *p);
void SetReflectionEye(void *view);
void SetClipEye(void *view);

int DrawReflectedCourse(void *part, void *view, int arg);
void BuildReflectionRing(void);
void LoadLightPolygons(void *p, int a, int b);
}

extern char g_logBuffer[];
extern char g_mapLight[];

struct MainLoopJobView {
    char pad0[11];
    unsigned char pauseMenuOpen;
    unsigned char paused;
};
extern MainLoopJobView *g_mainLoopJob;

/* The view being drawn: its camera matrix sits at +288. */
struct View {
    char pad0[208];
    char clipPlanes[80];
    float matrix[16];
    char pad352[312];
    int restartEvents;  /* the course events are to be taken afresh */
};

/* One course part, set up from another object file. */
struct CoursePart {
    CoursePart() { MapClipInit(this); }
    ~CoursePart() { MapClipFree(this); }
    char m[4048];
};

struct EventRecord {
    int m0;
    int m4[15];
};

struct CourseEvents {
    CourseEvents() { reverseLength = -1; }
    int m0;
    EventRecord *m4;
    int m8[8];
    int group;
    int reverseLength;
};

/* The pack file reader (src/system/PackFile.cpp). */
struct Pack {
    Pack() { PackInit(this); }
    void *m0;
    const char *m4;
    void *m8;
    int m12;
    int m16;
};

struct ShadeBase {
    ShadeBase() { EventListInit(this); }
    int m[13];
};

struct Shade : ShadeBase {
    Shade() { ResetEventList(this); }
    ~Shade() {}
};

struct Motion {
    Motion() { MapEnvInit(this); }
    ~Motion() { MapEnvDestroy(this); }
    char m[464];
};

struct MapClass {
    MapClass() { ExcelDataInit(this); }
    ~MapClass() { ExcelDataFree(this); }
    char m[16];
};

/* A direction: three floats and a padding word. */
struct Dir {
    float x, y, z;
    int w;
};
extern "C" void SetClipPushDirection(Dir *d);

class MapManager {
public:
    MapManager() { m_isValid = 0; seed = 0; }
    void AllocateFree(void *pack, int area);
    void Allocate(void *motionPack, void *classPack, int eventArg, int shadeArg, int motionA,
                  int motionB, int classArg, int a8, int a9, int a10, int a11, int a12, int a13,
                  int extra1, int extra0, int motionC);
    void Delete();
    void Update(int mode, View *view);
    int Draw(int mode, View *view, int arg);
    void RequestShadeRefresh();

    CoursePart parts[3];
    CourseEvents events;
    Pack motions;
    Pack classes;
    int m12232[2];
    int drawSetup[52];
    Shade eventList[1];
    int m12500[3];
    Motion env;
    MapClass mapClass;
    int m12992;
    int m12996;
    char m_isValid;
    char paused;
    int frameCount;
    int m13008;
    int textureArea;
    char restartEvents;
    int seed;
};

extern CourseEvents *g_currentCourseEvents;

/* @implements 0x028f80 us MapManager12AllocateFree
   WHAT IT DOES: Loads every texture of the given pack into the given texture area, and
   remembers that area so Delete can empty it. */
void MapManager::AllocateFree(void *data, int area)
{
    if (m_isValid)
        ErrorPrint("MapManager::Allocate  m_isValid == 0  in AllocateFree");
    Pack pack;
    int i;
    PackAttach(&pack, data);
    for (i = 0; i < PackEntryCount(&pack); i++)
        InitTexture(PackEntryData(&pack, i), PackEntrySize(&pack, i), area);
    textureArea = area;
}

/* @draft 0x029040 us MapManager8AllocateE
   WHAT IT DOES: Loads a course: reads the motion and map class packs, sets up the motion and
   event systems, loads the textures of the map class pack, creates the motions, then brings up
   the map class, the three course parts, the event and shading systems, optionally a further
   system, and marks the manager valid. Progress is logged to a text buffer.
   Remaining difference (8 words): the two stack arguments tested before the optional system
   are loaded into each other's registers (retail: first value in v1, its sltu result in v0), and
   the three first stores come out as 13016, isValid, 13020 where retail has 13020, 13016,
   isValid. Cause found for the last part (sched2, -da): the QI stores and the `li 1` carry the
   blockage insn as a direct dependant (5 dependants against 4 for the int store), so rank puts
   them ahead of 13020; the closing zero stores are in retail's order because sched picks the
   LAST of equal-rank stores first (mini test: the source order 12996, 13004, 13008, 12992 gives
   12992 first), and isValid is stored before restartEvents so that the `1` dies at the restartEvents store
   (killer first). Why retail's 13020 outranks the byte stores is not known. */
void MapManager::Allocate(void *motionPack, void *classPack, int eventArg, int shadeArg,
                          int motionA, int motionB, int classArg, int a8, int a9, int a10,
                          int a11, int a12, int a13, int extra1, int extra0, int motionC)
{
    int i;

    if (m_isValid)
        ErrorPrint("MapManager::Allocate  m_isValid == 0  in Allocate");
    Pack *motion = &motions;
    PackAttach(motion, motionPack);
    Pack *cls = &classes;
    PackAttach(cls, classPack);
    int *setup = drawSetup;
    MapEnvLoad(&env, motionA, motionB, motionC, setup[2]);
    CourseEvents *ev = &events;
    CourseEventsSetup(ev, eventArg, motion);
    ev->group = 0;
    int frame = setup[2];
    if (!motionC)
        frame = -1;
    ev->reverseLength = frame;
    for (i = 0; i < PackEntryCount(cls); i++)
        InitTexture(PackEntryData(cls, i), PackEntrySize(cls, i), -1);
    for (i = 0; i < PackEntryCount(motion); i++) {
        EventRecord *r = &ev->m4[i];
        SetCurrentMotionId(r->m0);
        InitModel(PackEntryData(motion, i), cls);
    }
    Printf(g_logBuffer, 1024, "Motion init\n");
    ExcelDataSet(&mapClass, classArg);
    Printf(g_logBuffer, 1024, "MapClass init\n");
    g_currentCourseEvents = ev;
    MapClipSetup(&parts[0], eventList);
    MapClipSetup(&parts[1], 0);
    MapClipSetup(&parts[2], 0);
    Printf(g_logBuffer, 1024, "Event init\n");
    ResetEventList(eventList);
    StartCourseEvents(shadeArg, 0);
    AllocEventList(eventList, 0);
    Printf(g_logBuffer, 1024, "Shade init\n");
    if (extra0 && extra1)
        LoadLightPolygons(g_mapLight, extra0, extra1);
    seed = 0x12dfc3e;
    m_isValid = 1;
    restartEvents = 1;
    m12996 = 0;
    frameCount = 0;
    m13008 = 0;
    m12992 = 0;
    BuildReflectionRing();
    Printf(g_logBuffer, 1024, "MapManager Allocate done\n");
}

/* @implements 0x0292fc us MapManager6Delete
   WHAT IT DOES: Frees the loaded course: releases the map class and motion entries, the
   motion system and the course textures, and shuts down the shading. */
void MapManager::Delete()
{
    int i;

    if (!m_isValid)
        ErrorPrint("MapManager::Allocate  m_isValid == 1  in Delete");
    for (i = 0; i < PackEntryCount(&classes); i++)
        FreeTexture(PackEntryData(&classes, i));
    for (i = 0; i < PackEntryCount(&motions); i++)
        FreeModel(PackEntryData(&motions, i));
    MapEnvFree(&env);
    ReleaseTextureArea(textureArea);
    FreeEventList(eventList);
    StopCourseEvents();
    m_isValid = 0;
}

/* @implements 0x0293e4 us MapManager6Update
   WHAT IT DOES: Updates the course part for the given mode (0, 1 or 2) against the view. In
   mode 0 the shading is updated first, and refreshed when a refresh was requested. */
void MapManager::Update(int mode, View *view)
{
    MainLoopJobView *job = g_mainLoopJob;

    paused = job->pauseMenuOpen || job->paused;
    if (view->restartEvents)
        restartEvents = 1;
    switch (mode) {
    case 0:
        BeginEventFrame(view, eventList, 0);
        events.group = 0;
        UpdateCourseEvents(0, view, drawSetup);
        if (restartEvents) {
            restartEvents = 0;
            RestartEventList(eventList, view);
        }
        StepEventList(eventList, 0, view, drawSetup);
        MapClipUpdate(&parts[0], view, drawSetup);
        break;
    case 1:
        events.group = 2;
        MapClipUpdate(&parts[1], view, drawSetup);
        break;
    case 2:
        events.group = 3;
        MapClipUpdate(&parts[2], view, drawSetup);
        break;
    }
}

/* @implements 0x029524 us MapManager4Draw
   WHAT IT DOES: Draws the course part for the given mode against the view and returns the
   updated draw state. Mode 2 draws with the view's forward direction; mode 4 draws course
   part 0 with the shading set for it. */
int MapManager::Draw(int mode, View *view, int arg)
{
    SetClipPlanes(view->clipPlanes);
    SetReflectionEye(view);
    switch (mode) {
    case 0:
        BeginEventFrame(view, eventList, 0);
        arg = MapClipDraw(&parts[0], view, 0, arg, 0);
        break;
    case 1:
        arg = MapClipDraw(&parts[1], view, 1, arg, 0);
        break;
    case 2: {
        SetClipEye(view);
        float *m = view->matrix;
        Dir dir = { -m[2], -m[6], -m[10], 0 };
        SetClipPushDirection(&dir);
        arg = DrawReflectedCourse(&parts[2], view, arg);
        break;
    }
    case 4:
        BeginEventFrame(view, eventList, 4);
        arg = MapClipDraw(&parts[0], view, 0, arg, 1);
        break;
    }
    return arg;
}

/* @implements 0x029688 us MapManager19RequestShadeRefresh
   WHAT IT DOES: Requests a shading refresh and resets the frame counter. */
void MapManager::RequestShadeRefresh()
{
    restartEvents = 1;
    frameCount = 0;
    ResetCourseEventCameraCuts();
}

MapManager g_mapManager;

/* @implements 0x0296b0 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the global map manager at start up and destroys it at exit. */
/* @implements 0x0297e4 us _GLOBAL__I
   WHAT IT DOES: Runs the start up half of the above. */
/* @implements 0x029804 us _GLOBAL__D
   WHAT IT DOES: Runs the exit half of the above. */
/* @draft 0x029824 us _ZN10MapManagerC1Ev
   WHAT IT DOES: Constructs the map manager: the three course parts, the event data, two empty
   pack readers, the shading, motion and map class systems; nothing is loaded yet.
   Remaining difference: retail keeps the one element shading array's construction loop (an
   iteration counter from 0 down to -1, with -1 rematerialised inside the loop), and its
   landing pad scales that counter; this compiler unrolls the single iteration away, which
   shifts everything after it. */
