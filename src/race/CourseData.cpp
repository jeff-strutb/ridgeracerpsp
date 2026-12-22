/* The course data object file (retail 0x037448 to 0x037abc). It shows and frees the course's
   scene ("Course<name>" and "Course<name>_Free"), loads the free texture area and hands every
   part of the course scene to the map manager, and finds the replay and computer car line
   data. It also holds the course database. */

#include <stdio.h>
#include <string.h>

/* A pair of values the settings hand back by value. */
struct Pair {
    int a;
    int b;
};

/* A data package or scene player: its entries are found by name. */
struct CPackage {
    void *FindFile(const char *name);
    int p0[70];
};

/* The sequence manager, as far as its settings and scene players are concerned. */
struct CSequence {
    Pair GetCourse();
    CPackage *FindScenePlayer(const char *name);
    void RequestScene(const char *name);
};
extern CSequence g_sequence;

/* A stream's settings, found by name. */
struct FileEntry {
    const char *name;
    int p4[2];
    int arg;
    int p16[2];
};
extern FileEntry g_fileTable[];
extern "C" int FindFileIndex(const char *name, const char *package);

/* The course collision areas of the map manager. */
struct CourseAreas {
    void Setup(void *road, int roadArg, void *danmen, void *runOff, int runOffArg,
                  void *roadPoly, void *runOffPoly);
};

/* The map manager. */
struct MapMgr {
    void AllocateFree(void *pack, int area);
    void Allocate(void *model, void *texMem, void *mapClip, void *event, void *envC,
                  void *envD, void *motion, void *roadArea, void *danmen, void *runOffArea,
                  void *runOffPoly, void *roadPoly, void *wallHit, void *lightPoint,
                  void *shadePoly, int reverse);
    CourseAreas *Areas() { return &areas; }
    char p0[12240];
    CourseAreas areas;
};
extern MapMgr g_mapManager;

/* The wall hit data. */
struct WallHit {
    void Load(void *data);
    int p0[8];
    int count;
    int slot[128];
};
extern WallHit g_wallHit;

namespace DB {
class CDataBase {
public:
    CDataBase() { Clear(); }
    virtual ~CDataBase() {}
    virtual int Set(void *data);
    virtual int ReturnZeroSlot3();
    virtual int ReturnZeroSlot4();
    virtual char *Data() { return (char *)table; }
    virtual void Clear();
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);

    unsigned int cols;
    unsigned int rows;
    int type;
    int offset;
    int colName;
    int rowName;
    int unread28;
    int unread32;
    int table;
};
}

extern unsigned char g_cellCopy[];
extern const int s_cellSize[];

/* The course database. */
DB::CDataBase g_courseDataBase;

/* @implements 0x037448 us ShowFreeScene
   WHAT IT DOES: Shows the course's free scene.
   HOW: formats "Course<name>_Free" from the current course and requests that scene
   WAITS: no
   entry: none (reads the course pair); exit: none */
void ShowFreeScene(void)
{
    char name[256];
    Pair p = g_sequence.GetCourse();
    sprintf(name, "Course%s_Free", (char *)p.a);
    g_sequence.RequestScene(name);
}

/* @implements 0x03749c us ShowScene
   WHAT IT DOES: Shows the course's scene.
   HOW: formats "Course<name>" from the current course and requests that scene
   WAITS: no
   entry: none; exit: none */
void ShowScene(void)
{
    char name[256];
    Pair p = g_sequence.GetCourse();
    sprintf(name, "Course%s", (char *)p.a);
    g_sequence.RequestScene(name);
}

/* @implements 0x0374f0 us LoadFreeTextures
   WHAT IT DOES: Loads the free scene's textures into the map manager's free texture area.
   HOW: finds the _Free scene player, takes its "TexVram" file and loads it into texture area 1
   WAITS: no
   entry: none; exit: none */
void LoadFreeTextures(void)
{
    char name[256];
    Pair p = g_sequence.GetCourse();
    sprintf(name, "Course%s_Free", (char *)p.a);
    g_mapManager.AllocateFree(g_sequence.FindScenePlayer(name)->FindFile("TexVram"), 1);
}

/* @implements 0x037568 us LoadCourse
   WHAT IT DOES: Loads the course: sets up the collision areas from the scene's road, run off
   and cross section data, the wall hits (with no wall touched yet), and hands the model,
   textures, clip, event, environment, motion, light and shade data to the map manager with
   the course's reverse flag from the course database.
   HOW: looks up every named file of the course scene, passes them to the course areas, the wall hits and the map manager, with the IsReverse cell of the course database
   WAITS: no
   entry: none; exit: g_wallHit cleared, g_cellCopy written */
void LoadCourse(void)
{
    char name[256];
    {
        Pair p = g_sequence.GetCourse();
        sprintf(name, "Course%s", (char *)p.a);
    }
    int i = FindFileIndex("RoadArea", name);
    int roadArg = g_fileTable[i].arg;
    i = FindFileIndex("RunOffArea", name);
    int runOffArg = g_fileTable[i].arg;
    void *roadArea = g_sequence.FindScenePlayer(name)->FindFile("RoadArea");
    void *danmen = g_sequence.FindScenePlayer(name)->FindFile("Danmen");
    void *runOffArea = g_sequence.FindScenePlayer(name)->FindFile("RunOffArea");
    void *roadPoly = g_sequence.FindScenePlayer(name)->FindFile("RoadPoly");
    void *runOffPoly = g_sequence.FindScenePlayer(name)->FindFile("RunOffPoly");
    void *wallHit = g_sequence.FindScenePlayer(name)->FindFile("WallHit");
    g_mapManager.Areas()->Setup(roadArea, roadArg, danmen, runOffArea, runOffArg, roadPoly,
                             runOffPoly);
    g_wallHit.Load(wallHit);
    g_wallHit.count = 0;
    for (int i = 0; i < 128; i++)
        g_wallHit.slot[i] = -1;
    void *model = g_sequence.FindScenePlayer(name)->FindFile("Model");
    void *texMem = g_sequence.FindScenePlayer(name)->FindFile("TexMem");
    void *mapClip = g_sequence.FindScenePlayer(name)->FindFile("MapClip");
    void *event = g_sequence.FindScenePlayer(name)->FindFile("Event");
    void *envC = g_sequence.FindScenePlayer(name)->FindFile("MapEnvC");
    void *envD = g_sequence.FindScenePlayer(name)->FindFile("MapEnvD");
    void *motion = g_sequence.FindScenePlayer(name)->FindFile("Motion");
    void *lightPoint = g_sequence.FindScenePlayer(name)->FindFile("LightPoint");
    void *shadePoly = g_sequence.FindScenePlayer(name)->FindFile("ShadePoly");
    {
        Pair p = g_sequence.GetCourse();
        char *c = (char *)p.a;
        char *f = g_courseDataBase.Get("IsReverse", c, 0, 0);
        memcpy(g_cellCopy, f, s_cellSize[1]);
    }
    g_mapManager.Allocate(model, texMem, mapClip, event, envC, envD, motion, roadArea, danmen,
                      runOffArea, runOffPoly, roadPoly, wallHit, lightPoint, shadePoly,
                      g_cellCopy[0]);
}

/* @implements 0x037938 us GetReplayData
   WHAT IT DOES: Returns the course scene's replay data.
   HOW: looks up the "Replay" file of the course scene
   WAITS: no
   entry: none; exit: its address */
void *GetReplayData(void)
{
    char name[256];
    Pair p = g_sequence.GetCourse();
    sprintf(name, "Course%s", (char *)p.a);
    return g_sequence.FindScenePlayer(name)->FindFile("Replay");
}

/* @implements 0x03799c us GetComCarLine
   WHAT IT DOES: Returns the course scene's computer car line data.
   HOW: looks up the "ComCarLine" file of the course scene
   WAITS: no
   entry: none; exit: its address */
void *GetComCarLine(void)
{
    char name[256];
    Pair p = g_sequence.GetCourse();
    sprintf(name, "Course%s", (char *)p.a);
    return g_sequence.FindScenePlayer(name)->FindFile("ComCarLine");
}

/* @implements 0x037a00 us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, constructs the course database (empty); at exit, destroys it. */

/* @implements 0x037a7c us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x037a9c us _GLOBAL__D_
   WHAT IT DOES: The exit entry for this file's static data. */
