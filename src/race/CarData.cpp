/* The car data object file (retail 0x036cb8 to 0x037448). It shows and frees the scenes of
   the cars in the race (the player cars' "<name>_M" and the computer cars' "<name>_S"), the
   car class scene "C<class>", and loads the cars' textures. It also holds the car database. */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

extern "C" void Printf(char *buf, int size, const char *fmt, ...);
extern char g_logBuffer[];
void *f_022de4(int area, void *file, int id);

/* A pair of values the settings hand back by value. */
struct Pair {
    char *a;
    int b;
};

/* A data package or scene player: its entries are found by name. */
struct CPackage {
    void *FindFile(const char *name);
    int m0[70];
};

/* The sequence manager, as far as its car settings and scene players are concerned. */
struct CSequence {
    Pair GetRival(int i);
    Pair f_003200(int i);
    CPackage *FindScenePlayer(const char *name);
    void *FindNamedData(const char *name);
    void RequestScene(const char *name);
};
extern CSequence g_sequence;

namespace DB {
class CDataBase {
public:
    CDataBase() { Clear(); }
    virtual ~CDataBase() {}
    virtual int Set(void *data);
    virtual int f_0368d8();
    virtual int f_0368e0();
    virtual char *Data() { return (char *)m36; }
    virtual void Clear();
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    int Find(const char *name, int *names, unsigned int n);

    unsigned int cols;
    unsigned int rows;
    int type;
    int offset;
    int colName;
    int rowName;
    int m28;
    int m32;
    int m36;
};
}

extern unsigned char g_cellValue[];
extern const int s_cellSize[];

/* A computer car's settings. */
static inline Pair GetS(int i)
{
    Pair r = g_sequence.GetRival(i);
    return r;
}

/* A player car's settings. */
static inline Pair GetM(int i)
{
    Pair r = g_sequence.f_003200(i);
    return r;
}

/* The car database. */
DB::CDataBase g_carDataBase;
/* A scene name being built. */
char D_240768[64];

/* @implements 0x036cb8 us f_036cb8
   WHAT IT DOES: Shows the free scenes of the two player cars and of the car class. */
void f_036cb8(void)
{
    for (int i = 0; i < 2; i++) {
        Pair p = g_sequence.f_003200(i);
        char *n = p.a;
        if (n) {
            sprintf(D_240768, "%s_M_Free", g_sequence.f_003200(i).a);
            g_sequence.RequestScene(D_240768);
        }
    }
    Pair p = g_sequence.GetRival(0);
    char *n = p.a;
    if (n) {
        char *c = g_sequence.GetRival(0).a;
        char *f = g_carDataBase.Get("Class", c, 0, 0);
        memcpy(g_cellValue, f, s_cellSize[1]);
        sprintf(D_240768, "C%d_Free", g_cellValue[0]);
        g_sequence.RequestScene(D_240768);
    }
}

/* @implements 0x036dec us f_036dec
   WHAT IT DOES: Shows the scenes of the two player cars (by car name and by car) and of the
   car class. */
void f_036dec(void)
{
    for (int i = 0; i < 2; i++) {
        Pair p = g_sequence.f_003200(i);
        char *n = p.a;
        if (n) {
            const char *col = "CarName";
            sprintf(D_240768, "%s_M", g_carDataBase.Get(col, g_sequence.f_003200(i).a, 0, 0));
            g_sequence.RequestScene(D_240768);
            sprintf(D_240768, "%s_M", g_sequence.f_003200(i).a);
            g_sequence.RequestScene(D_240768);
        }
    }
    Pair p = g_sequence.GetRival(0);
    char *n = p.a;
    if (n) {
        char *c = g_sequence.GetRival(0).a;
        char *f = g_carDataBase.Get("Class", c, 0, 0);
        memcpy(g_cellValue, f, s_cellSize[1]);
        sprintf(D_240768, "C%d", g_cellValue[0]);
        g_sequence.RequestScene(D_240768);
    }
}

/* @implements 0x036f84 us f_036f84
   WHAT IT DOES: Shows the scenes of the computer cars. */
void f_036f84(void)
{
    for (int i = 0; i < 14; i++) {
        Pair p = g_sequence.GetRival(i);
        char *n = p.a;
        if (n) {
            sprintf(D_240768, "%s_S", g_sequence.GetRival(i).a);
            g_sequence.RequestScene(D_240768);
        }
    }
}

/* @implements 0x03702c us f_03702c
   WHAT IT DOES: Shows the scenes of the computer cars, each twice. */
void f_03702c(void)
{
    for (int i = 0; i < 14; i++) {
        Pair p = g_sequence.GetRival(i);
        char *n = p.a;
        if (n) {
            sprintf(D_240768, "%s_S", g_sequence.GetRival(i).a);
            g_sequence.RequestScene(D_240768);
            sprintf(D_240768, "%s_S", g_sequence.GetRival(i).a);
            g_sequence.RequestScene(D_240768);
        }
    }
}

/* @draft 0x037108 us f_037108
   WHAT IT DOES: Loads the textures of the two player cars' free scenes, then those of the
   computer cars by their row in the car database; stops the game when a texture file is not
   valid.
   Remaining difference (4 words): in the second loop retail stores the settings pair to its
   two stack copies in the first loop's order (high words, then the low word of the copy, the
   variable's low word in the branch slot); here the two copies come out the other way
   (retail sw 4, 20, 16, slot 0; here 20, 4, 0, slot 16). Confirmed from the lreg MEM attrs:
   loop 1 has p at sp+0, r (GetM's local) at sp+16, as retail; loop 2 here reuses them swapped
   (p at 16, r at 0) because temp-slot reuse hands the newest freed slot (r's) to the first
   decl (p). Retail keeps p at 0 in loop 2, so its loop 2 allocates r's slot before p's (or
   differs in nesting). One p at function scope for both loops grows the function to 412 B. */
void f_037108(void)
{
    int i;
    for (i = 0; i < 2; i++) {
        Pair p = GetM(i);
        if (p.a) {
            sprintf(D_240768, "%s_M_Free", p.a);
            if (!f_022de4(1, g_sequence.FindScenePlayer(D_240768)->FindFile("Tex"), 0)) {
                Printf(g_logBuffer, 1, "Error(RCOViewerInit) : This RTS File is not RTS file.\n");
                abort();
            }
        }
    }
    for (i = 0; i < 14; i++) {
        Pair p = GetS(i);
        if (p.a) {
            sprintf(D_240768, "Tex%d",
                    g_carDataBase.Find(p.a, (int *)g_carDataBase.rowName, g_carDataBase.rows));
            if (!f_022de4(1, g_sequence.FindNamedData(D_240768), 0)) {
                Printf(g_logBuffer, 1, "Error(RCOViewerInit) : This RTS File is not RTS file.\n");
                abort();
            }
        }
    }
}

/* @implements 0x037294 us f_037294
   WHAT IT DOES: Loads the textures of the computer cars' scenes; stops the game when a
   texture file is not valid. */
void f_037294(void)
{
    for (int i = 0; i < 14; i++) {
        Pair p = GetS(i);
        char *n = g_sequence.GetRival(i).a;
        if (n) {
            sprintf(D_240768, "%s_S", p.a);
            if (!f_022de4(1, g_sequence.FindScenePlayer(D_240768)->FindFile("Tex"), 0)) {
                Printf(g_logBuffer, 1, "Error(RCOViewerInit) : This RTS File is not RTS file.\n");
                abort();
            }
        }
    }
}

/* @implements 0x03738c us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, constructs the car database (empty); at exit, destroys it. */

/* @implements 0x037408 us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x037428 us _GLOBAL__D_
   WHAT IT DOES: The exit entry for this file's static data. */
