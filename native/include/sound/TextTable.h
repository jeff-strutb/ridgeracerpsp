/* TextTable.h: reads "Name = value, value, ..." lines (src/sound/TextTable.cpp). */
#ifndef RR_SOUND_TEXTTABLE_H
#define RR_SOUND_TEXTTABLE_H

#include "rr/rr_types.h"

/* A row: its name, its line in the text and how many values it has. */
typedef struct TextRow {
    char    name[32];
    const char *line;
    int32_t n;
} TextRow;
RR_SIZE32(TextRow, 0x28);

typedef struct CReader {
    TextRow rows[128];
    char    buf[512];
    int32_t count;
} CReader;
RR_SIZE32(CReader, 0x1604);

void CReader_Init(CReader *self, const char *text, const char *end);
bool CReader_HasRow(CReader *self, const char *name);
int CReader_ValueCount(CReader *self, const char *name);        /* -1: no such row */
char *CReader_GetString(CReader *self, const char *name, int i);
char *CReader_GetText(CReader *self, const char *name);
int CReader_GetInt(CReader *self, const char *name, int i);
int CReader_Parse(CReader *self, const char *text, const char *end);
TextRow *CReader_FindRow(CReader *self, const char *name);
void CReader_Clear(CReader *self);
int CReader_ParseLine(CReader *self, const char *line);
int CReader_GetField(CReader *self, const char *s, int n, char *out);

#endif
