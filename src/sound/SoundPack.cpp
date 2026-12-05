/* The sound pack globals (retail 0x114a4c to 0x114bec): the pack file directory reader
   (g_nuPackFile, 0x115800) and the preload pack reader (g_packPreload, 0x114bfc), constructed at
   start up, and the plain functions the sound code calls them through. */

struct PackDataHeader;
struct PreloadHeader;

/* The pack directory reader (src/sound/NuCPackFile.cpp) and the preload pack reader
   (src/sound/PackPreload.cpp); the constructors are out of line in their object files. */
class CNuCPackFile {
public:
    CNuCPackFile();
    ~CNuCPackFile() {}
    int GetFileCount(PackDataHeader *h);
    int GetFileOffset(PackDataHeader *h, int fileNo);
    int GetUnitSize(PackDataHeader *h);
};

class CPackPreload {
public:
    CPackPreload();
    ~CPackPreload() {}
    int GetUnitSize(PreloadHeader *h);
    int GetStreamCount(PreloadHeader *h);
    int GetSize(PreloadHeader *h);
    int GetStreamOffset(PreloadHeader *h, int id);
};

CNuCPackFile g_nuPackFile;
CPackPreload g_packPreload;

extern "C" {
/* @implements 0x114a4c us PackFileCount
   WHAT IT DOES: Returns the number of files in a pack file. */
int PackFileCount(PackDataHeader *data)
{
    return g_nuPackFile.GetFileCount(data);
}

/* @implements 0x114a70 us PackFileOffset
   WHAT IT DOES: Returns file i's offset in a pack file. */
int PackFileOffset(PackDataHeader *data, int i)
{
    return g_nuPackFile.GetFileOffset(data, i);
}

/* @implements 0x114a9c us PackUnitSize
   WHAT IT DOES: Returns a pack file's unit size. */
int PackUnitSize(PackDataHeader *data)
{
    return g_nuPackFile.GetUnitSize(data);
}

/* @implements 0x114ac0 us PreloadUnitSize
   WHAT IT DOES: Returns a preload pack's unit size. */
int PreloadUnitSize(PreloadHeader *data)
{
    return g_packPreload.GetUnitSize(data);
}

/* @implements 0x114ae4 us PreloadStreamCount
   WHAT IT DOES: Returns a preload pack's stream count. */
int PreloadStreamCount(PreloadHeader *data)
{
    return g_packPreload.GetStreamCount(data);
}

/* @implements 0x114b08 us PreloadSize
   WHAT IT DOES: Returns a preload pack's size. */
int PreloadSize(PreloadHeader *data)
{
    return g_packPreload.GetSize(data);
}

/* @implements 0x114b2c us PreloadStreamOffset
   WHAT IT DOES: Returns stream id's offset in a preload pack. */
int PreloadStreamOffset(PreloadHeader *data, int id)
{
    return g_packPreload.GetStreamOffset(data, id);
}
}

/* @implements 0x114b58 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the two pack readers at start up. */
/* @implements 0x114bac us _GLOBAL__I
   WHAT IT DOES: The start up entry for this file's static data. */
/* @implements 0x114bcc us _GLOBAL__D
   WHAT IT DOES: The shutdown entry for this file's static data. */
