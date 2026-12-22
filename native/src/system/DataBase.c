/* The game's databases. A database is one table of the DB package: a header of counts and offsets,
   the column names, the row names, each column's type and data offset, and the cells. Cells are
   found by column and row name; text cells hold the offset of their string, and a text may be a
   comma separated list. */
#include <stdlib.h>
#include <string.h>
#include "system/DataBase.h"
#include "system/DiscFiles.h"

const int32_t s_cellSize[7] = { 4, 1, 2, 4, 4, 4, 4 };
int32_t g_cellCopy;             /* the last text cell's offset (cells are not aligned) */
char g_fieldBuffer[256];        /* one field of a comma separated text */

const CDataBaseVtbl g_CDataBaseVtbl = {
    CDataBase_Fini, CDataBase_Delete, CDataBase_Set, CDataBase_ReturnZeroSlot3,
    CDataBase_ReturnZeroSlot4, CDataBase_Data, CDataBase_Clear
};

/* An empty database. */
void CDataBase_Init(CDataBase *self)
{
    self->vt = &g_CDataBaseVtbl;
    CDataBase_Clear(self);
}

/* @from 0x036c78
   Nothing to release: the table belongs to its package. */
void CDataBase_Fini(CDataBase *self)
{
    self->vt = &g_CDataBaseVtbl;
}

/* @from 0x036c88 */
void CDataBase_Delete(CDataBase *self)
{
    CDataBase_Fini(self);
    free(self);
}

/* @from 0x03680c
   Takes a loaded table: reads the counts from its header and finds its six lists. Returns whether
   a table was given. */
int CDataBase_Set(CDataBase *self, void *data)
{
    const DiscDataBase *h = data;
    char *t = data;

    self->vt->Clear(self);
    self->table = t;
    if (!t)
        return 0;
    self->cols = h->cols;
    self->rows = h->rows;
    self->type = (const int32_t *)(t + h->type);
    self->offset = (const int32_t *)(t + h->offset);
    self->colName = (const int32_t *)(t + h->colName);
    self->rowName = (const int32_t *)(t + h->rowName);
    self->fifthList = (const int32_t *)(t + h->fifthList);
    self->sixthList = (const int32_t *)(t + h->sixthList);
    return 1;
}

/* @from 0x0368b0
   Forgets the table and every pointer into it. */
void CDataBase_Clear(CDataBase *self)
{
    self->cols = 0;
    self->rows = 0;
    self->type = NULL;
    self->offset = NULL;
    self->colName = NULL;
    self->rowName = NULL;
    self->fifthList = NULL;
    self->sixthList = NULL;
    self->table = NULL;
}

/* @from 0x0368d8
   A hook that does nothing here. */
int CDataBase_ReturnZeroSlot3(CDataBase *self)
{
    (void)self;
    return 0;
}

/* @from 0x0368e0
   A second hook that does nothing here. */
int CDataBase_ReturnZeroSlot4(CDataBase *self)
{
    (void)self;
    return 0;
}

/* @from 0x036cb0
   The table. */
char *CDataBase_Data(CDataBase *self)
{
    return self->table;
}

/* @from 0x0368e8
   The cell of a column and row found by name, each moved on by a number of columns or rows; NULL
   when either name is not in the table. */
char *CDataBase_Get(CDataBase *self, const char *col, const char *row, int colAdd, int rowAdd)
{
    int c, r;

    c = CDataBase_Find(self, col, self->colName, self->cols);
    if (c < 0)
        return NULL;
    r = CDataBase_Find(self, row, self->rowName, self->rows);
    if (r < 0)
        return NULL;
    return CDataBase_Cell(self, c + colAdd, r + rowAdd);
}

/* @from 0x036984
   The name add entries after key in a name list: after the first one when key is NULL, after the
   one past the end when key is not there. */
char *CDataBase_Lookup(CDataBase *self, const char *key, int add, const int32_t *names, uint32_t n)
{
    uint32_t i = 0;

    if (key) {
        for (; i < n; i++)
            if (strcmp(self->table + names[i], key) == 0)
                break;
    }
    return self->table + names[(int32_t)i + add];
}

/* @from 0x036a3c
   The index of a name in a name list, 0 for NULL, -1 when it is not there. */
int CDataBase_Find(CDataBase *self, const char *name, const int32_t *names, uint32_t n)
{
    uint32_t i;

    if (!name)
        return 0;
    for (i = 0; i < n; i++)
        if (strcmp(self->table + names[i], name) == 0)
            return (int)i;
    return -1;
}

/* @from 0x036ad0
   The address of a cell; for a text cell, its string. */
char *CDataBase_Cell(CDataBase *self, int col, int row)
{
    int t = self->type[col];
    char *p = self->table + self->offset[col] + s_cellSize[t] * row;

    if (t == DB_CELL_TEXT || t == DB_CELL_TEXT2) {
        memcpy(&g_cellCopy, p, sizeof g_cellCopy);
        return self->table + g_cellCopy;
    }
    return p;
}

/* @from 0x036b6c
   Field idx of a comma separated text, copied into the shared buffer; with a negative idx the whole
   text. The copy is not ended: what an earlier, longer field left behind it stays. */
char *CDataBase_Field(CDataBase *self, const char *col, const char *row, int idx)
{
    char *s = CDataBase_Get(self, col, row, 0, 0);
    char *end = s + strlen(s);
    char *start = s;
    int n = 0;

    if (idx < 0)
        return s;
    while (s <= end) {
        if (*s++ == ',') {
            if (n == idx)
                break;
            n++;
            start = s;
        }
    }
    strncpy(g_fieldBuffer, start, (size_t)(s - start - 1));
    return g_fieldBuffer;
}

/* @from 0x036c10
   The number of fields of a comma separated text. */
int CDataBase_Fields(CDataBase *self, const char *col, const char *row)
{
    const char *s = CDataBase_Get(self, col, row, 0, 0);
    int n = 1;

    for (; *s; s++)
        if (*s == ',')
            n++;
    return n;
}
