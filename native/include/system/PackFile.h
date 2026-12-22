/* PackFile.h: a block of data files packed into one buffer.
 *
 * Only files that stay as the disc has them are read this way. The pack files of textures
 * (TexVram, TexMem) come converted as one TexFile (system/TextureManager.h) and those of course
 * models as a CourseModelPack (race/CourseModel.h). */
#ifndef SYSTEM_PACKFILE_H
#define SYSTEM_PACKFILE_H

#include "race/CourseFiles.h"           /* DiscPackHeader, DiscPackEntry */
#include "rr/rr_types.h"

typedef struct PackFile {
    const char *base;
    const char *names;                  /* NULL: the entries have none */
    const DiscPackEntry *entries;
    int32_t count;
    int32_t headerWord4Copy;
} PackFile;
RR_SIZE32(PackFile, 0x14);

void PackFile_Init(PackFile *self);
void PackFile_InitWithData(PackFile *self, const void *data);
void PackFile_Attach(PackFile *self, const void *data);
void PackFile_ReadHeader(PackFile *self);
int  PackFile_GetEntryCount(PackFile *self);
int  PackFile_GetEntrySize(PackFile *self, int i);
void *PackFile_GetEntryData(PackFile *self, int i);
void *PackFile_FindEntryByName(PackFile *self, const char *name);
const char *PackFile_GetEntryName(PackFile *self, int i);

#endif
