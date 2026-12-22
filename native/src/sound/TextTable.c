/* The text table reader: parses "Name = value, value, ..." lines of a text file, up to a terminator
   line, into up to 128 named rows, and returns a row's values as strings or numbers. Tabs, spaces
   and commas separate values; '/' starts a comment. Used by the mixer configuration loader. */
#include <stdlib.h>
#include <string.h>

#include "sound/TextTable.h"

static inline int IsBlank(char c)
{
    return c == '\t' || c == ' ';
}

static inline int IsWord(char c)
{
    return c != '\t' && c != ' ';
}

static inline int IsEol(char c)
{
    return c == '\n' || c == '\r';
}

/* @from 0x114d34 0x114d6c
   Starts empty and, given a text and its terminator line, parses it. */
void CReader_Init(CReader *self, const char *text, const char *end)
{
    self->count = 0;
    if (text && end)
        CReader_Parse(self, text, end);
}

/* @from 0x114db4
   Returns whether row name exists. */
bool CReader_HasRow(CReader *self, const char *name)
{
    return CReader_FindRow(self, name) != 0;
}

/* @from 0x114dd4
   Returns row name's value count, -1 if there is no such row. */
int CReader_ValueCount(CReader *self, const char *name)
{
    TextRow *r = CReader_FindRow(self, name);

    if (r)
        return r->n;
    return -1;
}

/* @from 0x114e00
   Returns value i of row name as a string in the reader's buffer, or with i -1
   everything after the '=' to the end of the line; 0 if there is no such row. */
char *CReader_GetString(CReader *self, const char *name, int i)
{
    TextRow *r = CReader_FindRow(self, name);

    if (!r)
        return 0;
    if (i == -1) {
        const char *s = r->line;
        char *d = self->buf;
        while (*s != '=')
            s++;
        s++;
        while (*s != '\r' && *s != '\n')
            *d++ = *s++;
        *d = 0;
    } else {
        CReader_GetField(self, r->line, i + 2, self->buf);
    }
    return self->buf;
}

/* @from 0x114ee8
   Returns row name's whole value text. */
char *CReader_GetText(CReader *self, const char *name)
{
    return CReader_GetString(self, name, -1);
}

/* @from 0x114f04
   Returns value i of row name as a number, 0 if there is no such row. */
int CReader_GetInt(CReader *self, const char *name, int i)
{
    char *s = CReader_GetString(self, name, i);

    if (s)
        return atoi(s);
    return 0;
}

/* @from 0x114f3c
   Parses the text line by line up to the terminator line; returns 0, or the
   first failing line's code (1 for a repeated name, 2 for a line without '='). */
int CReader_Parse(CReader *self, const char *text, const char *end)
{
    int r;

    CReader_Clear(self);
    for (;;) {
        if (strncmp(text, end, strlen(end)) == 0)
            return 0;
        r = CReader_ParseLine(self, text);
        if (r)
            return r;
        while (*text != '\n')
            text++;
        text++;
    }
}

/* @from 0x114fe0
   Finds row name. */
TextRow *CReader_FindRow(CReader *self, const char *name)
{
    int i;

    for (i = 0; i < self->count; i++)
        if (strcmp(self->rows[i].name, name) == 0)
            return &self->rows[i];
    return 0;
}

/* @from 0x115060
   Empties the reader. */
void CReader_Clear(CReader *self)
{
    self->count = 0;
}

/* @from 0x115068
   Parses one line into a new row: its name, '=' and the values that follow.
   Returns 0 (also for a blank line), 1 if the name is already a row, 2 without the '='.
   A 129th row ends the program. */
int CReader_ParseLine(CReader *self, const char *line)
{
    char *b = self->buf;
    TextRow *r = &self->rows[self->count];

    CReader_GetField(self, line, 0, b);
    if (b[0] == 0)
        return 0;
    if (CReader_HasRow(self, b))
        return 1;
    strcpy(r->name, b);
    r->line = line;
    CReader_GetField(self, line, 1, b);
    if (b[0] != '=' || b[1] != 0)
        return 2;
    r->n = 0;
    while (CReader_GetField(self, line, r->n + 2, b))
        r->n++;
    if (++self->count == 128)
        exit(-1);
    return 0;
}

/* @from 0x115180
   Copies the n-th field of a line (fields split by tabs, spaces and commas) to
   out; returns 1 if the line has that field, 0 at the end of the line or a '/' comment. */
int CReader_GetField(CReader *self, const char *s, int n, char *out)
{
    int i;

    *out = 0;
    for (i = 0; i <= n; i++) {
        for (;;) {
            if (!(IsBlank(*s) || *s == ',' || *s == '\n' || *s == '\r' || *s == '/'))
                break;
            if (IsEol(*s) || *s == '/')
                return 0;
            s++;
        }
        for (;;) {
            if (!(IsWord(*s) && *s != ',' && *s != '\r' && *s != '\n'))
                break;
            if (i == n)
                *out++ = *s++;
            else
                s++;
        }
        if (i == n) {
            *out = 0;
            return 1;
        }
    }
    return 0;
}
