/* The game database object file (retail 0x03680c to 0x036cb8, DB::CDataBase). A database is
   one table loaded from a package: a header of counts and offsets, the column names, the row
   names, each column's type and data offset, and the cells. Cells are found by column and row
   name; text cells hold an offset to the string, and a text cell may hold a comma separated
   list. */

#include <string.h>

/* The size of a cell of each column type; types 5 and 6 are text (an offset to the string). */
extern const int s_cellSize[];

/* The value of the last text cell read (copied, as cells are not aligned). */
int g_cellCopy;
/* One field of a comma separated text cell. */
char g_fieldBuffer[256];

namespace DB {

class CDataBase {
public:
    virtual ~CDataBase() {}
    virtual int Set(void *data);
    virtual int ReturnZeroSlot3();
    virtual int ReturnZeroSlot4();
    virtual char *Data() { return (char *)table; }
    virtual void Clear();

    int Find(const char *name, int *names, unsigned int n);
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    char *Lookup(const char *key, int add, int *names, unsigned int n);
    char *Cell(int col, int row);
    char *Field(const char *col, const char *row, int idx);
    int Fields(const char *col, const char *row);

    unsigned int cols;   /* number of columns */
    unsigned int rows;   /* number of rows */
    /* The addresses of the table's lists, kept as plain words: each column's type, each
       column's data offset, the column names and the row names (offsets), and two more. */
    int type;
    int offset;
    int colName;
    int rowName;
    int fifthList;
    int sixthList;
    int table;             /* the loaded table */
};

/* @implements 0x03680c us _ZN2DB9CDataBase3SetEPv
   WHAT IT DOES: Takes a loaded table: clears the database, keeps the table and, when there is
   one, reads the column and row counts from its header and turns its six offsets into
   pointers. Returns whether a table was given. */
int CDataBase::Set(void *data)
{
    Clear();
    int *h = (int *)data;
    int ok = 0;
    table = (int)h;
    if (h) {
        ok = 1;
        cols = h[0];
        rows = h[1];
        type = (int)h + h[2];
        offset = (int)h + h[3];
        colName = (int)h + h[4];
        rowName = (int)h + h[5];
        fifthList = (int)h + h[6];
        sixthList = (int)h + h[7];
    }
    return ok;
}

/* @implements 0x0368b0 us _ZN2DB9CDataBase5ClearEv
   WHAT IT DOES: Forgets the table and every pointer into it. */
void CDataBase::Clear()
{
    cols = 0;
    rows = 0;
    type = 0;
    offset = 0;
    colName = 0;
    rowName = 0;
    fifthList = 0;
    sixthList = 0;
    table = 0;
}

/* @implements 0x0368d8 us _ZN2DB9CDataBase15ReturnZeroSlot3Ev
   WHAT IT DOES: A virtual hook that does nothing here; returns 0. */
int CDataBase::ReturnZeroSlot3()
{
    return 0;
}

/* @implements 0x0368e0 us _ZN2DB9CDataBase15ReturnZeroSlot4Ev
   WHAT IT DOES: A second virtual hook that does nothing here; returns 0. */
int CDataBase::ReturnZeroSlot4()
{
    return 0;
}

/* @implements 0x0368e8 us _ZN2DB9CDataBase3GetEPKcS2_ii
   WHAT IT DOES: Finds a cell by column and row name, each moved on by a number of columns or
   rows; returns 0 when either name is not in the table.
   HOW: looks both names up with Find, then Cell
   WAITS: no
   entry: this, column name, row name, columns and rows to add; exit: cell address or 0 */
char *CDataBase::Get(const char *col, const char *row, int colAdd, int rowAdd)
{
    int c = Find(col, (int *)colName, cols);
    if (c < 0)
        return 0;
    int r = Find(row, (int *)rowName, rows);
    if (r < 0)
        return 0;
    return Cell(c + colAdd, r + rowAdd);
}

/* @implements 0x036984 us _ZN2DB9CDataBase6LookupEPKciPij
   WHAT IT DOES: Finds the entry named key in a name list (the first one when key is null or
   not found, the one past the end) and returns the name add entries further on.
   HOW: linear strcmp scan of the name list, offsets taken from the table base
   WAITS: no
   entry: this, key, add, name list, count; exit: name string address */
char *CDataBase::Lookup(const char *key, int add, int *names, unsigned int n)
{
    unsigned int i = 0;
    if (key) {
        for (; i < n; i++) {
            if (strcmp((char *)(table + names[i]), key) == 0)
                break;
        }
    }
    return (char *)(table + names[i + add]);
}

/* @implements 0x036a3c us _ZN2DB9CDataBase4FindEPKcPij
   WHAT IT DOES: Returns the index of a name in a name list, 0 for a null name, -1 when it is
   not there.
   HOW: linear strcmp scan of the name list
   WAITS: no
   entry: this, name, name list, count; exit: index, 0 for null, -1 if absent */
int CDataBase::Find(const char *name, int *names, unsigned int n)
{
    unsigned int i = 0;
    if (!name)
        return 0;
    for (; i < n; i++) {
        if (strcmp((char *)(table + names[i]), name) == 0)
            return i;
    }
    return -1;
}

/* @implements 0x036ad0 us _ZN2DB9CDataBase4CellEii
   WHAT IT DOES: Returns the address of a cell; for a text cell, the address of its string.
   HOW: column type gives the stride and the base offset; a text cell's offset word is copied into g_cellCopy and added to the table
   WAITS: no
   entry: this, column index, row index; reads s_cellSize; exit: cell or string address, g_cellCopy written for text cells */
char *CDataBase::Cell(int col, int row)
{
    int t = ((int *)type)[col];
    char *p = (char *)(((int *)offset)[col] + table + s_cellSize[t] * row);
    if (t == 5 || t == 6) {
        memcpy(&g_cellCopy, p, s_cellSize[0]);
        return (char *)(table + g_cellCopy);
    }
    return p;
}

/* @implements 0x036b6c us _ZN2DB9CDataBase5FieldEPKcS2_i
   WHAT IT DOES: Returns field idx of a comma separated text cell, copied into a buffer; with a
   negative idx, the whole cell.
   HOW: Get the cell, scan for commas up to field idx, strncpy that field
   WAITS: no
   entry: this, column name, row name, idx; exit: g_fieldBuffer (or the whole cell for idx<0), buffer written */
char *CDataBase::Field(const char *col, const char *row, int idx)
{
    char *s = Get(col, row, 0, 0);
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
    strncpy(g_fieldBuffer, start, s - start - 1);
    return g_fieldBuffer;
}

/* @implements 0x036c10 us _ZN2DB9CDataBase6FieldsEPKcS2_
   WHAT IT DOES: Returns the number of fields of a comma separated text cell.
   HOW: Get the cell and count its commas
   WAITS: no
   entry: this, column name, row name; exit: field count */
int CDataBase::Fields(const char *col, const char *row)
{
    char *s = Get(col, row, 0, 0);
    char *end = s + strlen(s);
    int n = 1;
    while (s <= end) {
        if (*s++ == ',')
            n++;
    }
    return n;
}

}

extern const int s_cellSize[] = { 4, 1, 2, 4, 4, 4, 4 };

/* @implements 0x036c78 us _ZN2DB9CDataBaseD1Ev
   WHAT IT DOES: The destructor (nothing to free). */

/* @implements 0x036c88 us _ZN2DB9CDataBaseD0Ev
   WHAT IT DOES: The deleting destructor. */

/* @implements 0x036cb0 us _ZN2DB9CDataBase4DataEv
   WHAT IT DOES: Returns the loaded table. */
