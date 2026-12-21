/* The stream pre-load object file (retail 0x095cb8 to 0x095f84, Stream::CStreamPreLoad): the
   pre-load header and buffer of the streamed sound pack (one pack). The header tells the
   unit size, the number of streams, the pack size and where each stream sits in the
   buffer. */

void SoundDebugPrint(const char *fmt, ...);

extern "C" {
int PreloadUnitSize(void *header);
int PreloadStreamCount(void *header);
int PreloadSize(void *header);
int PreloadStreamOffset(void *header, int stream);
}

namespace Stream {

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
    int SearchBuffAddr(int pack, int stream);

    void *packHeader;   /* the pre-load header */
    char *buffer;   /* the pre-load buffer */
};

/* @implements 0x095cb8 us _ZN6Stream14CStreamPreLoadC2Ev
   WHAT IT DOES: Makes the pre-load data with no header and no buffer (base object
   constructor). */
/* @implements 0x095cc4 us _ZN6Stream14CStreamPreLoadC1Ev
   WHAT IT DOES: The same (complete object constructor). */
CStreamPreLoad::CStreamPreLoad()
{
    packHeader = 0;
    buffer = 0;
}

/* @implements 0x095cd0 us _ZN6Stream14CStreamPreLoadD2Ev
   WHAT IT DOES: Nothing to release (base object destructor). */
/* @implements 0x095cd8 us _ZN6Stream14CStreamPreLoadD1Ev
   WHAT IT DOES: Nothing to release (complete object destructor). */
CStreamPreLoad::~CStreamPreLoad()
{
}

/* @implements 0x095ce0 us _ZN6Stream14CStreamPreLoad7SetBuffEiPv
   WHAT IT DOES: Takes the pack's pre-load buffer. Returns 0, or -1 for a bad pack or no
   buffer. */
int CStreamPreLoad::SetBuff(int pack, void *buf)
{
    if (pack < 0 || pack >= 1) {
        SoundDebugPrint("StreamPreLoad: SetBuff Failed! Invalid PackID[%d]\n", pack);
        return -1;
    }
    if (!buf) {
        SoundDebugPrint("StreamPreLoad: SetBuff Failed! Buffer is NULL\n");
        return -1;
    }
    buffer = (char *)buf;
    SoundDebugPrint("StreamPreLoad: PackID[%d] SetBuff[0x%x]\n", pack, buf);
    return 0;
}

/* @implements 0x095d44 us _ZN6Stream14CStreamPreLoad9ResetBuffEi
   WHAT IT DOES: Forgets the pack's pre-load buffer. Returns 0, or -1 for a bad pack. */
int CStreamPreLoad::ResetBuff(int pack)
{
    if (pack < 0 || pack >= 1) {
        SoundDebugPrint("StreamPreLoad: ResetBuff Failed! Invalid PackID[%d]\n", pack);
        return -1;
    }
    buffer = 0;
    SoundDebugPrint("StreamPreLoad: PackID[%d] ResetBuff\n", pack);
    return 0;
}

/* @implements 0x095d8c us _ZN6Stream14CStreamPreLoad9SetHeaderEiPv
   WHAT IT DOES: Registers the pack's pre-load header. Returns 0, or -1 for a bad pack. */
int CStreamPreLoad::SetHeader(int pack, void *header)
{
    if (pack >= 0 && pack < 1) {
        SoundDebugPrint("StreamPreLoad: SetHeader PackID[%d]\n", pack);
        packHeader = header;
    } else {
        SoundDebugPrint("StreamPreLoad: SetHeader Failed! Invalid PackID[%d]\n", pack);
        return -1;
    }
    return 0;
}

/* @implements 0x095de8 us _ZN6Stream14CStreamPreLoad18IsHeaderRegisteredEi
   WHAT IT DOES: Whether the pack's pre-load header is registered. */
int CStreamPreLoad::IsHeaderRegistered(int pack)
{
    if (pack < 0 || pack >= 1) {
        SoundDebugPrint("StreamPreLoad: IsHeaderRegistered Failed! Invalid PackID[%d]\n", pack);
        return 0;
    }
    return packHeader != 0;
}

/* @implements 0x095e24 us _ZN6Stream14CStreamPreLoad11GetUnitSizeEi
   WHAT IT DOES: Returns the pack's pre-load unit size, or -1. */
int CStreamPreLoad::GetUnitSize(int pack)
{
    if (pack < 0 || pack >= 1) {
        SoundDebugPrint("StreamPreLoad: GetUnitSize Failed! Invalid PackID[%d]\n", pack);
        return -1;
    }
    if (!packHeader) {
        SoundDebugPrint("StreamPreLoad: GetUnitSize Failed! Pack[%d] has not been Registered yet.\n", pack);
        return -1;
    }
    return PreloadUnitSize(packHeader);
}

/* @implements 0x095e70 us _ZN6Stream14CStreamPreLoad12GetStreamNumEi
   WHAT IT DOES: Returns the pack's number of pre-loaded streams, or -1. */
int CStreamPreLoad::GetStreamNum(int pack)
{
    if (pack < 0 || pack >= 1) {
        SoundDebugPrint("StreamPreLoad: GetStreamNum Failed! Invalid PackID[%d]\n", pack);
        return -1;
    }
    if (!packHeader) {
        SoundDebugPrint("StreamPreLoad: GetStreamNum Failed! Pack[%d] has not been Registered yet.\n", pack);
        return -1;
    }
    return PreloadStreamCount(packHeader);
}

/* @implements 0x095ebc us _ZN6Stream14CStreamPreLoad11GetPackSizeEi
   WHAT IT DOES: Returns the pack's pre-load size, or -1. */
int CStreamPreLoad::GetPackSize(int pack)
{
    if (pack < 0 || pack >= 1) {
        SoundDebugPrint("StreamPreLoad: GetPackSize Failed! Invalid PackID[%d]\n", pack);
        return -1;
    }
    if (!packHeader) {
        SoundDebugPrint("StreamPreLoad: GetPackSize Failed! Pack[%d] has not been Registered yet.\n", pack);
        return -1;
    }
    return PreloadSize(packHeader);
}

/* @draft 0x095f08 us _ZN6Stream14CStreamPreLoad14SearchBuffAddrEii
   WHAT IT DOES: Returns where a stream sits in the pack's pre-load buffer, or 0.
   Returns int (the caller in StreamData.cpp takes it as int); as a pointer the null-return
   heuristic changes the branch predictions, though not the 15 differing words.
   Remaining difference: the `!buffer` arm written first gives retail's layout (success out of
   line after the shared log call); left: retail sets a0 to the Buff message before the
   `bnez v0` (lui before, addiu in the slot, as for the other two messages), here the slot
   takes the success path's `move a0,v1` and the message follows the branch. */
int CStreamPreLoad::SearchBuffAddr(int pack, int stream)
{
    const char *error = "StreamPreLoad: SearchBuffAddr Failed! Invalid PackID[%d]\n";

    if (!(pack < 0 || pack >= 1)) {
        error = "StreamPreLoad: SearchBuffAddr Failed! Pack[%d] has not been Registered yet.\n";
        if (packHeader) {
            error = "StreamPreLoad: SearchBuffAddr Failed! Buff[%d] has not been Registered yet.\n";
            if (buffer) {
                int off = PreloadStreamOffset(packHeader, stream);
                if (off < 0)
                    return 0;
                return (int)(buffer + off);
            }
        }
    }
    SoundDebugPrint(error, pack);
    return 0;
}

}
