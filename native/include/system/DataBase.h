/* DataBase.h: DB::CDataBase, a table of the DB package: cells found by column and row name.
 * (DataBase.cpp, RaceDataBase.cpp.)
 *
 * The table stays as the disc has it (DiscDataBase in system/DiscFiles.h). */
#ifndef SYSTEM_DATABASE_H
#define SYSTEM_DATABASE_H

#include "rr/rr_types.h"

/* A row, held by its name: a pointer to the name inside the table, as Lookup returns it. */
typedef struct DbRow {
    const char *name;                   /* NULL: none */
    int32_t row;                        /* its number, set only for a saved replay (RaceSetup.c) */
} DbRow;
RR_SIZE32(DbRow, 0x8);

typedef struct CDataBase CDataBase;
typedef struct CDataBaseVtbl {
    void (*Fini)(CDataBase *self);
    void (*Delete)(CDataBase *self);
    int  (*Set)(CDataBase *self, void *data);
    int  (*ReturnZeroSlot3)(CDataBase *self);
    int  (*ReturnZeroSlot4)(CDataBase *self);
    char *(*Data)(CDataBase *self);
    void (*Clear)(CDataBase *self);
} CDataBaseVtbl;
RR_SIZE32(CDataBaseVtbl, 0x1c);

/* The types of a column. */
enum { DB_CELL_4 = 0, DB_CELL_1 = 1, DB_CELL_2 = 2, DB_CELL_TEXT = 5, DB_CELL_TEXT2 = 6 };
extern const int32_t s_cellSize[7];     /* 4, 1, 2, 4, 4, 4, 4 */

struct CDataBase {
    const CDataBaseVtbl *vt;
    uint32_t cols, rows;
    const int32_t *type;                /* per column */
    const int32_t *offset;              /* per column: where its cells start in the table */
    const int32_t *colName;             /* offsets of the names in the table */
    const int32_t *rowName;
    const int32_t *fifthList, *sixthList;
    char *table;                        /* the file, NULL: none */
};
RR_SIZE32(CDataBase, 0x28);
RR_OFF32(CDataBase, table, 0x24);
extern const CDataBaseVtbl g_CDataBaseVtbl;

void CDataBase_Init(CDataBase *self);
void CDataBase_Fini(CDataBase *self);
void CDataBase_Delete(CDataBase *self);
int  CDataBase_Set(CDataBase *self, void *data);                /* whether there was a table */
int  CDataBase_ReturnZeroSlot3(CDataBase *self);
int  CDataBase_ReturnZeroSlot4(CDataBase *self);
char *CDataBase_Data(CDataBase *self);
void CDataBase_Clear(CDataBase *self);
/* The index of a name in a name list: 0 for NULL, -1 when it is not there. */
int  CDataBase_Find(CDataBase *self, const char *name, const int32_t *names, uint32_t n);
/* The cell of a column and row, each moved on by a number; NULL when a name is not there. A text
   cell gives its string. Cells of 2 and 4 bytes need not be aligned: read them with DbInt, DbShort
   or DbFloat. */
char *CDataBase_Get(CDataBase *self, const char *col, const char *row, int colAdd, int rowAdd);
/* The name add entries after key (after the first, for NULL) in a name list: rows with
   self->rowName and self->rows. */
char *CDataBase_Lookup(CDataBase *self, const char *key, int add, const int32_t *names, uint32_t n);
char *CDataBase_Cell(CDataBase *self, int col, int row);
/* Field idx of a comma separated text cell, in a shared buffer; idx < 0: the whole cell. */
char *CDataBase_Field(CDataBase *self, const char *col, const char *row, int idx);
int  CDataBase_Fields(CDataBase *self, const char *col, const char *row);

static inline int32_t DbInt(const void *cell)   { int32_t v; memcpy(&v, cell, 4); return v; }
static inline int16_t DbShort(const void *cell) { int16_t v; memcpy(&v, cell, 2); return v; }
static inline float   DbFloat(const void *cell) { float v; memcpy(&v, cell, 4); return v; }

/* The row of that name (and add rows on). */
static inline DbRow DbFindRow(CDataBase *t, const char *name, int add)
{
    DbRow r = { NULL, 0 };
    if (name)
        r.name = CDataBase_Lookup(t, name, add, t->rowName, t->rows);
    return r;
}

extern char g_fieldBuffer[256];
extern int32_t g_cellCopy;
extern CDataBase g_raceDataBase;        /* the "Race" table */
extern CDataBase g_carDataBase, g_courseDataBase;       /* defined with the race's data */
extern CDataBase g_menuBgmDataBase;                     /* defined with the sound's */

#endif
