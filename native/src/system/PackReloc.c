/* PackReloc.c: setting up a loaded course model. */
#include "system/PackReloc.h"
#include "system/TextureGroup.h"

/* @from 0x0fe990 */
CourseModel *RelocatePackage(CourseModel *p)
{
    for (uint32_t i = 0; i < p->npieces; i++)
        RelocTexFile(p->piece[i]);
    BuildTexGroups(p);
    return p;
}

/* @from 0x0fea0c */
void PackInitPartTexture(CourseModel *p, int i)
{
    (void)p;
    (void)i;
    TexInit0();
    TexSetup();
}
