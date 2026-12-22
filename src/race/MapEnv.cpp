/* The map environment (retail 0x0d7ee4 to 0x0da414): Map::CExcelData, a table exported from a
   spreadsheet (a header with the row count and column offsets, the data, and the column
   names, each after a one-letter type), and Map::CMapEnv, the course's lighting and fog keyed
   by course distance, loaded from the race database and interpolated each frame. */

#include <string.h>

extern "C" {
void SetDitherSecondPair(void *p);
void Printf(char *buf, int n, const char *fmt, ...) throw();
int puts(const char *fmt, ...);
}

/* The value of the last cell read from the game database (copied, as cells are not aligned). */
union Cell {
    unsigned char b;
    float f;
    int i;
};
extern Cell g_cellCopy;

/* The log line buffer. */
extern char g_logBuffer[];

/* A vector of four floats. */
struct Vec4 {
    float x, y, z, w;
};
extern "C" Vec4 *Vec3Normalize(Vec4 *d, const Vec4 *a);

namespace DB {
/* The game database (see src/system/DataBase.cpp); here the stack tables read by the loader. */
class CDataBase {
public:
    CDataBase() { Clear(); }
    virtual ~CDataBase() {}
    virtual int Set(void *data);
    virtual int ReturnZeroSlot3();
    virtual int ReturnZeroSlot4();
    virtual char *Data() { return (char *)m36; }
    virtual void Clear();
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    int Find(const char *name, int *names, unsigned n);

    /* The size of a cell of each column type. */
    static const int s_cellSize[7] __asm__("s_cellSize");
    /* One cell by its column and row, copied out as cells are not aligned. */
    unsigned char Byte(const char *col, const char *row, int colAdd = 0, int rowAdd = 0)
    {
        char *cell = Get(col, row, colAdd, rowAdd);
        memcpy(&g_cellCopy, cell, s_cellSize[1]);
        return g_cellCopy.b;
    }
    /* A colour byte of the course row, as 0 to 1. */
    float Level(const char *col) { return (float)Byte(col, "Course") / 255.9f; }
    float Float(const char *col, const char *row, int colAdd = 0, int rowAdd = 0)
    {
        char *cell = Get(col, row, colAdd, rowAdd);
        memcpy(&g_cellCopy, cell, s_cellSize[4]);
        return g_cellCopy.f;
    }
    int Int(const char *col, const char *row, int colAdd = 0, int rowAdd = 0)
    {
        char *cell = Get(col, row, colAdd, rowAdd);
        memcpy(&g_cellCopy, cell, s_cellSize[3]);
        return g_cellCopy.i;
    }

    int Rows() const { return rows; }
    int cols;
    int rows;
    int type;
    int offset;
    int *colName;
    int *rowName;
    int fifthList;
    int sixthList;
    int m36;
};
}

namespace Map {

/* The exported table's header: the row count, then from +16 the column offsets. */
struct ExcelHeader {
    int count;
    int m4[3];
    int offs[1];
};

/* The exported file's header: offsets of the data and of the names. */
struct ExcelFile {
    int m0;
    int data;
    int names;
};

class CExcelData {
public:
    CExcelData();
    virtual ~CExcelData();
    void Set(ExcelFile *f);
    char *Name(int i);
    char *Column(int i);
    int Type(const char *name);
    int Find(const char *name);
    char *Get(const char *name);
    char *At(int i);
    void Init();

    ExcelHeader *head;
    char *data;
    char *names;
};

/* @implements 0x0d7ee4 us _ZN3Map10CExcelDataC2Ev
   WHAT IT DOES: Base object constructor: sets the vtable. */
/* @implements 0x0d7ef4 us _ZN3Map10CExcelDataC1Ev
   WHAT IT DOES: Complete object constructor: the same. */
CExcelData::CExcelData()
{
}

/* @implements 0x0d7f04 us _ZN3Map10CExcelDataD2Ev
   WHAT IT DOES: Base object destructor: nothing to free. */
/* @implements 0x0d7f14 us _ZN3Map10CExcelDataD1Ev
   WHAT IT DOES: Complete object destructor: the same. */
/* @implements 0x0d7f24 us _ZN3Map10CExcelDataD0Ev
   WHAT IT DOES: Deleting destructor. */
CExcelData::~CExcelData()
{
}

/* @implements 0x0d7f4c us _ZN3Map10CExcelData3Set
   WHAT IT DOES: Takes an exported file: the header is the file itself, the data and the
   names are at the offsets it gives. */
void CExcelData::Set(ExcelFile *f)
{
    head = (ExcelHeader *)f;
    data = (char *)(f->data + (int)f);
    names = (char *)(f->names + (int)f);
    Init();
}

/* @implements 0x0d7f84 us _ZN3Map10CExcelData4Name
   WHAT IT DOES: The i-th of the strings in the names area (0 when there are fewer). */
char *CExcelData::Name(int i)
{
    char *p = names;
    for (int k = 0; k < head->count; k++) {
        if (k == i)
            return p;
        while (*p)
            p++;
        p++;
    }
    return 0;
}

/* @implements 0x0d7fdc us _ZN3Map10CExcelData6Column
   WHAT IT DOES: The data of column i. */
char *CExcelData::Column(int i)
{
    int *o = &head->offs[i];
    return data + *o;
}

/* @implements 0x0d7ff8 us _ZN3Map10CExcelData4Type
   WHAT IT DOES: A column's type from its type letter: 0 integer, 1 float, -1 unknown. */
int CExcelData::Type(const char *name)
{
    if (name[0] == 'i')
        return 0;
    if (name[0] == 'f')
        return 1;
    return -1;
}

/* @implements 0x0d8020 us _ZN3Map10CExcelData4Find
   WHAT IT DOES: The index of the column with the given name (after its type letter), or -1.
   HOW: walks the packed name list: a type letter then the name; skips a name with an unrotated
   top-tested loop (`for (;;) { if (!*q) break; q++; }`, handbook rule 44), then one more byte.
   WAITS: no
   entry: a0 this, a1 name; exit: v0 the column index or -1 */
int CExcelData::Find(const char *name)
{
    char *p = names;
    for (int i = 0; i < head->count; i++) {
        char *q = p + 1;
        if (strcmp(name, q) == 0)
            return i;
        if (*p) {
            for (;;) {
                if (!*q)
                    break;
                q++;
            }
            q++;
        }
        p = q;
    }
    return -1;
}

/* @implements 0x0d80d0 us _ZN3Map10CExcelData3Get
   WHAT IT DOES: The data of the column with the given name, or 0. */
char *CExcelData::Get(const char *name)
{
    int i = Find(name);
    if (i < 0)
        return 0;
    return Column(i);
}

/* @implements 0x0d8114 us _ZN3Map10CExcelData2At
   WHAT IT DOES: The data of column i. */
char *CExcelData::At(int i)
{
    return Column(i);
}

/* @implements 0x0d8130 us _ZN3Map10CExcelData4Init
   WHAT IT DOES: Nothing. */
void CExcelData::Init()
{
}

/* A light key: its course distance, the fog's two distance pairs, the light colour and its
   strength, and the ambient level. */
struct LightKey {
    float key;
    float fog[4];
    unsigned char r, g, b, a;
    unsigned char ambient;
};

/* A fog key: a course distance and a value. */
struct FogKey {
    float key;
    float value;
};

/* The fog: two (distance, level) pairs and the graphics engine commands built from them. */
struct Fog {
    float d0, d1;
    float l0, l1;
    unsigned int cmdEnd;
    unsigned int cmdDist;
    unsigned int cmdColor;
    float start;
    float end;
};

/* A float's bits. */
static inline unsigned int Bits(float f)
{
    union {
        float f;
        unsigned int u;
    } b;
    b.f = f;
    return b.u;
}

class CMapEnv {
public:
    CMapEnv();
    virtual ~CMapEnv();
    void SetModel(void *m);
    void Free();
    void Load(void *course, void *light, int flip, int total);
    void MakeFog(Fog *f, float *col);
    void Update(float t, float wrap);
    float FogAt(float t, float wrap);

    char pad4[12];
    float mAmb[3];
    float mAmbW;
    float cAmb[3];
    float cAmbW;
    Vec4 diffDir;
    Vec4 shadowDir;
    float mDiff[3];
    float mDiffW;
    float cDiff[3];
    float cDiffW;
    float mSpec[3];
    float mSpecW;
    float cSpec[3];
    float cSpecW;
    float mSpecP, cSpecP;
    float pad152[2];
    float dEnv[3];
    float dEnvW;
    float light[8];
    Fog fog;
    Fog bfog;
    float cull;
    float pad284;
    float sdw[4];
    float ambShade;
    unsigned int ambient;
    long smoke[3];
    char pad324[12];
    float key[3];
    float keyW;
    int zeroAtLoad352;
    float oneAtLoad356;
    float sdwMin, sdwMax, specMin, specMax;
    void *model;
    int cls;
    float tireRot;
    float fovY;
    char pad392[8];
    Vec4 sun;
    unsigned char sunType, sunR, sunG, sunB, sunA;
    int sunW, sunH;
    unsigned char glareLoop, glareMul, glareThr;
    LightKey *keys;
    int nKeys;
    FogKey *fogKeys;
    int nFogKeys;
    float last;
};

/* @implements 0x0d8138 us _ZN3Map7CMapEnvC2Ev
   WHAT IT DOES: Base object constructor: no tables yet. */
/* @implements 0x0d8150 us _ZN3Map7CMapEnvC1Ev
   WHAT IT DOES: Complete object constructor: the same. */
CMapEnv::CMapEnv()
{
    keys = 0;
    fogKeys = 0;
}

/* @implements 0x0d8168 us _ZN3Map7CMapEnvD2Ev
   WHAT IT DOES: Base object destructor: frees the tables. */
/* @implements 0x0d8190 us _ZN3Map7CMapEnvD1Ev
   WHAT IT DOES: Complete object destructor: the same. */
/* @implements 0x0d81b8 us _ZN3Map7CMapEnvD0Ev
   WHAT IT DOES: Deleting destructor. */
CMapEnv::~CMapEnv()
{
    Free();
}

/* @implements 0x0d81f0 us _ZN3Map7CMapEnv8SetModel
   WHAT IT DOES: Keeps the course model and passes it on to 0x02db7c. */
void CMapEnv::SetModel(void *m)
{
    model = m;
    SetDitherSecondPair(m);
}

/* @implements 0x0d8210 us _ZN3Map7CMapEnv4Free
   WHAT IT DOES: Frees the fog and light tables. */
void CMapEnv::Free()
{
    if (keys)
        delete[] keys;
    keys = 0;
    if (fogKeys)
        delete[] fogKeys;
    fogKeys = 0;
}

/* @implements 0x0d8270 us _ZN3Map7CMapEnv4Load
   WHAT IT DOES: Loads the course's lighting from two game database tables (the course table,
   whose "Course" row holds the settings, and the light table, one row per key). In the light
   table column RZP is the course distance; a negative value ends a section: first the light
   keys, then the fog keys. Both are counted, allocated and read (reversed along the lap when
   flip is set: the distance becomes total - distance - 1): per light key the fog distances
   and levels, the colour, and the road reference (when the table has that column); per fog
   key the distance and one level. The course row then gives the back mirror's fog (a default
   and a warning when absent) and its colour, the map and car ambient, diffuse and specular
   colours (bytes scaled by a strength), the diffuse and shadow directions (normalised), the
   cull range, shadow and smoke colours, the key light (defaults when absent), dither (passed
   to SetModel), class, the sun (type, direction, colour, size), glare, ambient shade and the
   car's tyre rotation and field of view (defaults when absent). It ends by updating the
   lighting for course distance 0 and logging each step.
   HOW: a cell is found, copied to the read buffer and given by type (Byte, Float, Int);
   Level gives a byte of the course row over 255.9, which is how every colour is kept. */
void CMapEnv::Load(void *course, void *lightDb, int flip, int total)
{
    DB::CDataBase db1;
    DB::CDataBase db2;
    Printf(g_logBuffer, 1024, "MapEnv Init\n");
    db1.Set(course);
    db2.Set(lightDb);
    Printf(g_logBuffer, 1024, "MapEnv Init Num DynamicParam : %d\n", db2.rows);
    int i = 0;
    nKeys = 0;
    nFogKeys = 0;
    for (; i < db2.Rows(); i++) {
        if (db2.Float("RZP", 0, 0, i) < 0.0f)
            break;
        nKeys++;
    }
    i++;
    for (; i < db2.Rows(); i++) {
        if (db2.Float("RZP", 0, 0, i) < 0.0f)
            break;
        nFogKeys++;
    }
    Printf(g_logBuffer, 1024, "NumDynamicParam : %d , %d\n", nKeys, nFogKeys);
    keys = new LightKey[nKeys];
    fogKeys = new FogKey[nFogKeys];
    for (i = 0; i < nKeys; i++) {
        int j;
        if (flip) {
            j = nKeys - i - 1;
            keys[j].key = ((float)total - db2.Float("RZP", 0, 0, i)) - 1.0f;
        } else {
            j = i;
            keys[i].key = db2.Float("RZP", 0, 0, i);
        }
        keys[j].fog[0] = db2.Float("Near", 0, 0, i) * 1000.0f;
        keys[j].fog[1] = db2.Float("Far", 0, 0, i) * 1000.0f;
        keys[j].fog[2] = db2.Float("Max", 0, 0, i);
        keys[j].fog[3] = db2.Float("Min", 0, 0, i);
        keys[j].r = db2.Byte("FogR", 0, 0, i);
        keys[j].g = db2.Byte("FogG", 0, 0, i);
        keys[j].b = db2.Byte("FogB", 0, 0, i);
        keys[j].a = db2.Byte("FogA", 0, 0, i);
        int col = db2.Find("RoadRef", db2.colName, db2.cols);
        if (col == -1)
            keys[j].ambient = col;
        else
            keys[j].ambient = db2.Byte("RoadRef", 0, 0, i);
    }
    for (i = 0; i < nFogKeys; i++) {
        int j;
        int row = i + nKeys + 1;
        if (flip) {
            j = nFogKeys - i - 1;
            fogKeys[j].key = ((float)total - db2.Float("RZP", 0, 0, row)) - 1.0f;
        } else {
            j = i;
            fogKeys[i].key = db2.Float("RZP", 0, 0, row);
        }
        fogKeys[j].value = db2.Float("Near", 0, 0, row);
    }
    Printf(g_logBuffer, 1024, "MapEnv Init  pass1\n");
    if (db1.Find("BFogNear", db1.colName, db1.cols) == -1) {
        bfog.d0 = 200000.0f;
        bfog.d1 = 1000000.0f;
        bfog.l0 = 0.0f;
        bfog.l1 = 255.0f;
        light[4] = 0.5f;
        light[5] = 0.5f;
        light[6] = 0.5f;
        puts("Warnning!! BackMirror Fog Prameter undefined");
    } else {
        bfog.d0 = db1.Float("BFogNear", "Course") * 1000.0f;
        bfog.d1 = db1.Float("BFogFar", "Course") * 1000.0f;
        bfog.l1 = db1.Float("BFogMax", "Course");
        bfog.l0 = db1.Float("BFogMin", "Course");
        float a = db1.Level("BFogA");
        light[4] = db1.Level("BFogR") * a;
        light[5] = db1.Level("BFogG") * a;
        light[6] = db1.Level("BFogB") * a;
    }
    MakeFog(&bfog, &light[4]);
    {
        float a = db1.Level("MAmbA");
        mAmb[0] = db1.Level("MAmbR") * a;
        mAmb[1] = db1.Level("MAmbG") * a;
        mAmb[2] = db1.Level("MAmbB") * a;
        a = db1.Level("CAmbA");
        cAmb[0] = db1.Level("CAmbR") * a;
        cAmb[1] = db1.Level("CAmbG") * a;
        cAmb[2] = db1.Level("CAmbB") * a;
        a = db1.Level("MDiffA");
        mDiff[0] = db1.Level("MDiffR") * a;
        mDiff[1] = db1.Level("MDiffG") * a;
        mDiff[2] = db1.Level("MDiffB") * a;
        a = db1.Level("CDiffA");
        cDiff[0] = db1.Level("CDiffR") * a;
        cDiff[1] = db1.Level("CDiffG") * a;
        cDiff[2] = db1.Level("CDiffB") * a;
        a = db1.Level("MSpeA");
        mSpec[0] = db1.Level("MSpeR") * a;
        mSpec[1] = db1.Level("MSpeG") * a;
        mSpec[2] = db1.Level("MSpeB") * a;
        a = db1.Level("CSpeA");
        cSpec[0] = db1.Level("CSpeR") * a;
        cSpec[1] = db1.Level("CSpeG") * a;
        cSpec[2] = db1.Level("CSpeB") * a;
    }
    mSpecP = db1.Float("MSpeP", "Course");
    cSpecP = db1.Float("CSpeP", "Course");
    {
        float a = db1.Level("DEnvA");
        dEnv[0] = db1.Level("DEnvR") * a;
        dEnv[1] = db1.Level("DEnvG") * a;
        dEnv[2] = db1.Level("DEnvB") * a;
    }
    diffDir.x = db1.Float("DiffX", "Course");
    diffDir.y = db1.Float("DiffY", "Course");
    diffDir.z = db1.Float("DiffZ", "Course");
    Vec3Normalize(&diffDir, &diffDir);
    cull = db1.Float("CullRange", "Course") * 1000.0f;
    shadowDir.x = db1.Float("SdwX", "Course");
    shadowDir.y = db1.Float("SdwY", "Course");
    shadowDir.z = db1.Float("SdwZ", "Course");
    Vec3Normalize(&shadowDir, &shadowDir);
    sdw[0] = db1.Level("SdwR");
    sdw[1] = db1.Level("SdwG");
    sdw[2] = db1.Level("SdwB");
    sdw[3] = db1.Level("SdwA");
    {
        float a = db1.Level("SmokeA");
        smoke[0] = (int)((float)db1.Byte("SmokeR", "Course") * a);
        smoke[1] = (int)((float)db1.Byte("SmokeG", "Course") * a);
        smoke[2] = (int)((float)db1.Byte("SmokeB", "Course") * a);
    }
    if (db1.Find("KeyR", db1.colName, db1.cols) == -1) {
        key[0] = 0.0f;
        key[1] = 0.0f;
        key[2] = 1.0f;
        zeroAtLoad352 = 0;
        sdwMin = 0.3f;
        oneAtLoad356 = 1.0f;
        sdwMax = 0.5f;
        specMin = -0.2f;
        specMax = 0.7f;
    } else {
        key[0] = db1.Float("KeyR", "Course");
        key[1] = db1.Float("KeyG", "Course");
        key[2] = db1.Float("KeyB", "Course");
        zeroAtLoad352 = 0;
        oneAtLoad356 = 1.0f;
        sdwMin = db1.Float("SdwMin", "Course");
        sdwMax = db1.Float("SdwMax", "Course");
        specMin = db1.Float("SpecMin", "Course");
        specMax = db1.Float("SpecMax", "Course");
    }
    if (db1.Find("Dither", db1.colName, db1.cols) != -1)
        SetModel((void *)db1.Byte("Dither", "Course"));
    else
        SetModel(0);
    int col = db1.Find("Class", db1.colName, db1.cols);
    if (col != -1)
        cls = db1.Byte("Class", "Course");
    else
        cls = col;
    sunType = db1.Byte("SunS_Type", "Course");
    sun.x = db1.Float("SunS_X", "Course");
    sun.y = db1.Float("SunS_Y", "Course");
    sun.z = db1.Float("SunS_Z", "Course");
    Vec3Normalize(&sun, &sun);
    sunR = db1.Byte("SunS_R", "Course");
    sunG = db1.Byte("SunS_G", "Course");
    sunB = db1.Byte("SunS_B", "Course");
    sunA = db1.Byte("SunS_A", "Course");
    sunW = db1.Int("SunS_W", "Course");
    sunH = db1.Int("SunS_H", "Course");
    glareLoop = db1.Byte("Glare_Loop", "Course");
    glareMul = db1.Byte("Glare_Baisuu", "Course");
    glareThr = db1.Byte("Glare_Shikiichi", "Course");
    ambShade = db1.Level("AmbShade");
    if (db1.Find("CarGetFovY", db1.colName, db1.cols) == -1) {
        tireRot = 0.0f;
        fovY = 30.0f;
    } else {
        tireRot = db1.Float("CarGetTireRot", "Course");
        fovY = db1.Float("CarGetFovY", "Course");
    }
    Printf(g_logBuffer, 1024, "MapEnv Init pass2\n");
    last = -1.0f;
    Update(0.0f, 10000.0f);
    Printf(g_logBuffer, 1024, "MapEnv Init Done\n");
}

/* @draft 0x0d9f8c us _ZN3Map7CMapEnv7MakeFog
   WHAT IT DOES: Builds the fog commands: the line through the two (distance, level) pairs
   gives the distances where the level is 0 and 255; the end, the reciprocal span and the
   colour (from 0..1 components) become graphics engine commands.
   HOW: the first distance and level are read once, into locals, ahead of the second ones; read
   again in the later blocks they would each cost a register copy. The start is worked out
   before the end: the end, as the last user of the line's terms, is then issued first.
   The slope's variable also takes the span, which keeps it in f5; the colour parts are read
   blue first, so red ends the pointer's life and is issued ahead of blue.
   DIFFERS: 24 words, the right size: the end command is finished in the wait for the start's division,
   while the colour's pointer still lives, so it has a3; retail finishes it after the colour is read, in
   the a2 the pointer leaves, and has its bits in a0 for v0. 255 and 0 have f6 and f4, retail f4 and f6.
   The bits taken through the end's address give it its f1; through a union it has f2. The three guards
   as one inline helper, or 255 in a variable at the top: no better.
   WAITS: no
   entry: the fog, its colour; exit: its commands and the two distances */
void CMapEnv::MakeFog(Fog *f, float *col)
{
    float d0 = f->d0;
    float d = f->d1 - d0;
    if (d == 0.0f)
        d = 1e-06f;
    float l0 = f->l0;
    float k = (f->l1 - l0) / d;
    if (k == 0.0f)
        k = 1e-06f;
    float b = l0 - k * d0;
    float start = (0.0f - b) / k;
    float end = (255.0f - b) / k;
    f->start = start;
    f->end = end;
    k = end - start;
    int blue = (int)(col[2] * 255.0f);
    int green = (int)(col[1] * 255.0f);
    int red = (int)(col[0] * 255.0f);
    f->cmdColor = red | (green << 8) | (blue << 16) | 0xcf000000;
    if (k == 0.0f)
        k = 1e-06f;
    f->cmdEnd = (*(unsigned int *)&end >> 8) | 0xcd000000;
    float rate = 1.0f / k;
    f->cmdDist = (*(unsigned int *)&rate >> 8) | 0xce000000;
}

/* @implements 0x0da098 us _ZN3Map7CMapEnv6Update
   WHAT IT DOES: For a course distance (wrapping at the lap length) finds the light keys
   around it and blends them: the fog pairs, the light colour scaled by its strength, and
   the ambient level; then rebuilds the fog commands. Nothing when the distance is
   unchanged. */
void CMapEnv::Update(float t, float wrap)
{
    if (t == last)
        return;
    int n = nKeys;
    LightKey *cur = keys;
    last = t;
    LightKey *next = &keys[1 % n];
    for (int i = 0; i < n; i++) {
        LightKey *e = (LightKey *)(i * sizeof(LightKey) + (int)keys);
        if (t < e->key)
            break;
        cur = e;
        next = &keys[(i + 1) % n];
    }
    float b = next->key;
    float a = cur->key;
    if (b < a) {
        b += wrap;
        if (t < a)
            t += wrap;
    }
    float d = b - a;
    float r;
    if (t < a)
        r = 0.0f;
    else if (d == 0.0f)
        r = 0.0f;
    else
        r = (t - a) / d;
    float s = 1.0f - r;
    fog.d0 = s * cur->fog[0] + r * next->fog[0];
    fog.d1 = s * cur->fog[1] + r * next->fog[1];
    fog.l1 = s * cur->fog[2] + r * next->fog[2];
    fog.l0 = s * cur->fog[3] + r * next->fog[3];
    float k = (s * (float)cur->a + r * (float)next->a) / 255.9f / 255.9f;
    light[0] = (s * (float)cur->r + r * (float)next->r) * k;
    light[1] = (s * (float)cur->g + r * (float)next->g) * k;
    light[2] = (s * (float)cur->b + r * (float)next->b) * k;
    int v = (int)(s * (float)cur->ambient + r * (float)next->ambient);
    ambient = v | (v << 8) | (v << 16);
    MakeFog(&fog, light);
}

/* @implements 0x0da324 us _ZN3Map7CMapEnv5FogAt
   WHAT IT DOES: The fog key value at a course distance, blended between the keys around
   it; 0 without keys. */
float CMapEnv::FogAt(float t, float wrap)
{
    int n = nFogKeys;
    if (n == 0)
        return 0.0f;
    FogKey *cur = fogKeys;
    FogKey *next = &fogKeys[1];
    for (int i = 0; i < n; i++) {
        FogKey *e = (FogKey *)(i * sizeof(FogKey) + (int)fogKeys);
        if (t < e->key)
            break;
        cur = e;
        next = &fogKeys[(i + 1) % n];
    }
    float b = next->key;
    float a = cur->key;
    if (b < a) {
        b += wrap;
        if (t < a)
            t += wrap;
    }
    float d = b - a;
    float r;
    if (t < a)
        r = 0.0f;
    else if (d == 0.0f)
        r = 0.0f;
    else
        r = (t - a) / d;
    return (1.0f - r) * cur->value + r * next->value;
}

}
