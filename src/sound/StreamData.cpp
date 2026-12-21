/* The stream data object file (retail 0x095704 to 0x095c1c, Stream::CStreamData): the pack
   file headers of the streamed sounds (one pack) and the pre-load buffers that go with them.
   It answers how many files a pack holds, where a file starts and what it is called, and
   passes the pre-load requests on to its CStreamPreLoad. */

#include <string.h>

void SoundDebugPrint(const char *fmt, ...);

extern "C" {
int PackFileCount(void *header);
int PackFileOffset(void *header, int file);
}

/* Packs whose files are fixed rather than listed in a header (none). */
extern const int g_packIsFixed[] = { 0 };
/* Each pack's file name prefix. */
extern const char *const g_packPrefixes[] = { 0 };

int FixedPackFileCount(int pack);
char *FixedPackFileName(int pack, int file);

namespace Stream {

/* The pre-load buffers (their own object file). */
class CStreamPreLoad {
public:
    CStreamPreLoad();
    ~CStreamPreLoad();
    int SetBuff(int pack, void *buf);
    int ResetBuff(int pack);
    int SetHeader(int pack, void *header);
    int IsHeaderRegistered(int pack);
    int GetUnitSize(int pack);
    int GetStreamNum(int pack);
    int GetPackSize(int pack);
    int SearchBuffAddr(int pack, int a);
    void *packHeader;
    void *buffer;
};

class CStreamData {
public:
    CStreamData();
    ~CStreamData();
    int SetPackHeader(int pack, void *header);
    int GetFileNum(int pack);
    int GetOffset(int pack, int file);
    int GetFileName(int pack, int file, char *out);
    int PreLoadSetBuff(int pack, void *buf);
    int PreLoadResetBuff(int pack);
    int PreLoadIsHeaderRegistered(int pack);
    int PreLoadSetHeader(int pack, void *header);
    int PreLoadGetUnitSize(int pack);
    int PreLoadGetStreamNum(int pack);
    int PreLoadGetPackSize(int pack);
    int PreLoadSearchBuff(int pack, int a);

    void *packHeader;       /* the pack header */
    CStreamPreLoad *preLoad;
};

/* @implements 0x095704 us _ZN6Stream11CStreamDataC2Ev
   WHAT IT DOES: Makes the pack data with no header and a new pre-load object (base object
   constructor). */
/* @implements 0x09575c us _ZN6Stream11CStreamDataC1Ev
   WHAT IT DOES: The same (complete object constructor). */
CStreamData::CStreamData()
{
    packHeader = 0;
    preLoad = new CStreamPreLoad;
}

/* @implements 0x0957b4 us _ZN6Stream11CStreamDataD2Ev
   WHAT IT DOES: Deletes the pre-load object (base object destructor). */
/* @implements 0x095804 us _ZN6Stream11CStreamDataD1Ev
   WHAT IT DOES: The same (complete object destructor). */
CStreamData::~CStreamData()
{
    delete preLoad;
    preLoad = 0;
}

/* @implements 0x095854 us _ZN6Stream11CStreamData13SetPackHeaderEiPv
   WHAT IT DOES: Registers a pack's header. Returns 0, or -1 for a bad pack. */
int CStreamData::SetPackHeader(int pack, void *header)
{
    if (pack < 0 || pack >= 1) {
        SoundDebugPrint("StreamData: SetPackHeader Failed! Invalid PackID[%d]\n", pack);
        return -1;
    }
    packHeader = header;
    return 0;
}

/* @implements 0x095890 us _ZN6Stream11CStreamData10GetFileNumEi
   WHAT IT DOES: Returns the number of files in a pack, or -1. The count is returned through
   its own variable (n = -1 on failure): a separate `return n` arm is hoisted above the test by
   ce2, which puts the result in v1. */
int CStreamData::GetFileNum(int pack)
{
    if (pack < 0 || pack >= 1) {
        SoundDebugPrint("StreamData: GetFileNum Failed! Invalid PackID[%d]\n", pack);
        return -1;
    }
    if (g_packIsFixed[pack]) {
        int n = FixedPackFileCount(pack);
        if (n < 0) {
            SoundDebugPrint("StreamData: GetFileNum Failed! Invalid PackID[%d]\n", pack);
            n = -1;
        }
        return n;
    }
    if (!packHeader) {
        SoundDebugPrint("StreamData: GetFileNum Failed! Pack[%d] has not been Registered yet.\n", pack);
        return -1;
    }
    return PackFileCount(packHeader);
}

/* @draft 0x09590c us _ZN6Stream11CStreamData9GetOffsetEii
   WHAT IT DOES: Returns where a file of a pack starts, or -1.
   Remaining difference: retail loads the unregistered pack message's address before the
   header test (lui/addiu, beqz into the shared log call); here the call path comes first and
   the address is loaded in the log block. */
int CStreamData::GetOffset(int pack, int file)
{
    int r;
    if (pack < 0 || pack >= 1) {
        SoundDebugPrint("StreamData: GetOffset Failed! Invalid PackID[%d]\n", pack);
        r = -1;
    } else if (g_packIsFixed[pack]) {
        r = 0;
    } else if (packHeader) {
        r = PackFileOffset(packHeader, file);
    } else {
        SoundDebugPrint("StreamData: GetOffset Failed! Pack[%d] has not been Registered yet.\n", pack);
        r = -1;
    }
    return r;
}

/* @implements 0x095974 us _ZN6Stream11CStreamData11GetFileNameEiiPc
   WHAT IT DOES: Builds a file's name (the pack's prefix, the file's name and ".nps"). Returns
   0, or -1 for a bad file. */
int CStreamData::GetFileName(int pack, int file, char *out)
{
    char *name = FixedPackFileName(pack, file);
    if (!name) {
        SoundDebugPrint("StreamData: GetFileName Failed! Invalid FileNo[%d]\n", file);
        return -1;
    }
    strcpy(out, g_packPrefixes[pack]);
    strcat(out, name);
    strcat(out, ".nps");
    return 0;
}

/* @implements 0x095a1c us _ZN6Stream11CStreamData14PreLoadSetBuffEiPv
   WHAT IT DOES: Gives a pack its pre-load buffer. Returns the result, or -1. */
int CStreamData::PreLoadSetBuff(int pack, void *buf)
{
    if (!preLoad) {
        SoundDebugPrint("StreamData: PreLoadSethBuff Failed! CStreamPreLoad is NULL \n");
        return -1;
    }
    return preLoad->SetBuff(pack, buf);
}

/* @implements 0x095a58 us _ZN6Stream11CStreamData16PreLoadResetBuffEi
   WHAT IT DOES: Takes a pack's pre-load buffer away. Returns the result, or -1. */
int CStreamData::PreLoadResetBuff(int pack)
{
    if (!preLoad) {
        SoundDebugPrint("StreamData: PreLoadResethBuff Failed! CStreamPreLoad is NULL \n");
        return -1;
    }
    return preLoad->ResetBuff(pack);
}

/* @implements 0x095a94 us _ZN6Stream11CStreamData25PreLoadIsHeaderRegisteredEi
   WHAT IT DOES: Whether a pack's pre-load header is registered. */
int CStreamData::PreLoadIsHeaderRegistered(int pack)
{
    if (!preLoad) {
        SoundDebugPrint("StreamData: PreLoadIsHeaderRegistered Failed! CStreamPreLoad is NULL \n");
        return 0;
    }
    return preLoad->IsHeaderRegistered(pack);
}

/* @implements 0x095ad4 us _ZN6Stream11CStreamData16PreLoadSetHeaderEiPv
   WHAT IT DOES: Registers a pack's pre-load header. Returns the result, or -1. */
int CStreamData::PreLoadSetHeader(int pack, void *header)
{
    if (!preLoad) {
        SoundDebugPrint("StreamData: PreLoadSetHeader Failed! CStreamPreLoad is NULL \n");
        return -1;
    }
    return preLoad->SetHeader(pack, header);
}

/* @implements 0x095b10 us _ZN6Stream11CStreamData18PreLoadGetUnitSizeEi
   WHAT IT DOES: Returns a pack's pre-load unit size, or -1. */
int CStreamData::PreLoadGetUnitSize(int pack)
{
    if (!preLoad) {
        SoundDebugPrint("StreamData: PreLoadGetUnitSize Failed! CStreamPreLoad is NULL \n");
        return -1;
    }
    return preLoad->GetUnitSize(pack);
}

/* @implements 0x095b4c us _ZN6Stream11CStreamData19PreLoadGetStreamNumEi
   WHAT IT DOES: Returns a pack's number of pre-loaded streams, or -1. */
int CStreamData::PreLoadGetStreamNum(int pack)
{
    if (!preLoad) {
        SoundDebugPrint("StreamData: PreLoadGetStreamNum Failed! CStreamPreLoad is NULL \n");
        return -1;
    }
    return preLoad->GetStreamNum(pack);
}

/* @implements 0x095b88 us _ZN6Stream11CStreamData18PreLoadGetPackSizeEi
   WHAT IT DOES: Returns a pack's pre-load size, or -1. */
int CStreamData::PreLoadGetPackSize(int pack)
{
    if (!preLoad) {
        SoundDebugPrint("StreamData: PreLoadGetPackSize Failed! CStreamPreLoad is NULL \n");
        return -1;
    }
    return preLoad->GetPackSize(pack);
}

/* @implements 0x095bc4 us _ZN6Stream11CStreamData17PreLoadSearchBuffEii
   WHAT IT DOES: Returns the address of a stream in a pack's pre-load buffer, or 0. */
int CStreamData::PreLoadSearchBuff(int pack, int a)
{
    if (!preLoad) {
        SoundDebugPrint("StreamData: PreLoadSearchBuff Failed! CStreamPreLoad is NULL \n");
        return 0;
    }
    return preLoad->SearchBuffAddr(pack, a);
}

}

/* @implements 0x095c04 us _Z18FixedPackFileCounti
   WHAT IT DOES: The number of files of a fixed pack: 30, or -1 for a bad pack. */
int FixedPackFileCount(int pack)
{
    return pack != 0 ? -1 : 30;
}

/* @implements 0x095c14 us _Z17FixedPackFileNameii
   WHAT IT DOES: The name of a file of a fixed pack; there are no names (0). */
char *FixedPackFileName(int pack, int file)
{
    return 0;
}
