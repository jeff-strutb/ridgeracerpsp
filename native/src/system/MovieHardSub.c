/* The subtitles of the introductions: a table of the times each message is shown, from the package
   MovieHardSub, whose lines are "STR from to message" and at the end "END". */
#include <stdio.h>
#include <string.h>
#include "sequence/MenuBase.h"
#include "system/Graphics.h"
#include "system/LoadJob.h"
#include "system/MoviePlayer.h"

/* @from 0x08a3c0 0x08a41c
   An empty table, and how the texts are drawn. */
void CMovieHardSub_Init(CMovieHardSub *self)
{
    self->x = 240;
    self->y = 236;
    self->oneLineY = 246;
    self->shadowOffset = 1;
    self->scale = 0.8f;
    self->shadowMode = 1;
    self->fadeFrames = 10;
    self->alpha = 1.0f;
    self->count = 0;
    self->alphaStep = self->alpha / (float)self->fadeFrames;
}

/* @from 0x08a478 0x08a480
   Nothing to release. */
void CMovieHardSub_Fini(CMovieHardSub *self)
{
    (void)self;
}

/* The number at *p, up to the character that ends it, which is passed. */
static int ReadNumber(const char **p, char end)
{
    int n = 0;

    while (**p && **p != end)
        n = n * 10 + *(*p)++ - '0';
    if (**p)
        ++*p;
    return n;
}

/* @from 0x08a488
   Reads the table: 0, or 1 when a line begins with something else. */
int CMovieHardSub_Load(CMovieHardSub *self)
{
    CPackage pkg;
    const char *p;
    char word[64];
    int i, n = 0, ret = 0;

    CPackage_Init(&pkg);
    CPackage_Allocate(&pkg, "MovieHardSub", NULL, 0);
    CPackage_Load(&pkg, 0);
    p = CPackage_FindFile(&pkg, "Hardsub");
    while (p && *p) {
        CMovieHardSub_Clear(self, word, sizeof word);
        for (i = 0; *p && *p != ' ' && *p != '\n'; p++)
            if (i < (int)sizeof word - 1)
                word[i++] = *p;
        if (*p)
            p++;
        if (strcmp("END", word) == 0) {
            self->count = n;
            break;
        }
        if (strcmp("STR", word) != 0 || n >= RR_COUNT(self->start)) {
            fprintf(stderr, "ERROR : (work)%s\n", word);
            ret = 1;
            break;
        }
        self->start[n] = ReadNumber(&p, ' ');
        self->end[n] = ReadNumber(&p, ' ');
        self->id[n] = ReadNumber(&p, '\n');
        n++;
    }
    CPackage_Release(&pkg);
    return ret;
}

/* @from 0x08a6f8 */
void CMovieHardSub_Clear(CMovieHardSub *self, char *buf, int n)
{
    (void)self;
    memset(buf, 0, (size_t)n);
}

static void DrawMessage(const CMovieHardSub *self, int message, int dx, int y, float shade, int width)
{
    CMenuLayer_DrawTextScaled(g_movieTextLayer, self->x + dx, y, message, width, self->scale, self->scale,
                              shade, shade, shade, self->alpha);
}

/* @from 0x08bfa8
   Draws the messages whose time it is, each with its shadow; one of a single line stands a little
   lower. */
int CMovieHardSub_Draw(CMovieHardSub *self)
{
    int frame = g_moviePlayer->frames;
    int i, y, d = self->shadowOffset;

    if (!g_movieShowSubtitles || !g_movieTextLayer)
        return 0;
    for (i = 0; i < self->count; i++) {
        if (frame < self->start[i] || frame > self->end[i])
            continue;
        y = CMenuLayer_CountTextLines(g_movieTextLayer, self->id[i], 0) == 1 ? self->oneLineY : self->y;
        BeginCallList();
        if (self->shadowMode == 2)
            DrawMessage(self, self->id[i], -d, y - d, 1.0f, 0);
        if (self->shadowMode > 0)
            DrawMessage(self, self->id[i], d, y + d, 1.0f, 0);
        DrawMessage(self, self->id[i], 0, y, 0.0f, 480);
        EndCallList();
    }
    return 0;
}
