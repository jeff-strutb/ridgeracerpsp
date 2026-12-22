/* A model package object file (retail 0x0fe990 to 0x0fea38). A loaded package holds a count
   of parts and a table of their offsets from the package's start; setting it up turns the
   offsets into pointers, sets up each part and the package, and writes the data cache back
   so the graphics hardware sees the result. */

struct TexModel;
struct TexFile;
void BuildTexGroups(TexModel *);
void RelocTexFile(TexFile *);
void TexSetup();

extern "C" {
void sceKernelDcacheWritebackAll(void);
void TexInit0(void *part);
}

/* A loaded package. */
struct Pack {
    short m0[3];
    unsigned short n;   /* parts */
    int part[1];        /* offsets from the package's start, then pointers */
};

/* @implements 0x0fe990 us RelocatePackage
   WHAT IT DOES: Sets a loaded package up in place: relocates each part's offset to a
   pointer and sets the part up, then sets up the package and writes the data cache back.
   Returns the package. */
Pack *RelocatePackage(Pack *p)
{
    for (int i = 0; i < p->n; i++) {
        p->part[i] += (int)p;
        RelocTexFile((TexFile *)(void *)p->part[i]);
    }
    BuildTexGroups((TexModel *)p);
    sceKernelDcacheWritebackAll();
    return p;
}

/* @implements 0x0fea0c us PackInitPartTexture
   WHAT IT DOES: Hands part i of a set up package to TexInit0 (empty in retail), then calls
   f_0cbfc8. */
void PackInitPartTexture(Pack *p, int i)
{
    TexInit0((void *)p->part[i]);
    TexSetup();
}
