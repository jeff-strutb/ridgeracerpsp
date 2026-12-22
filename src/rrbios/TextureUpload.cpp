/* Texture upload (retail 0x024aec to 0x024fb4): running a loaded texture's GE command lists,
   setting up the GE for a texture straight from a texture file, and copying a texture's
   palette and pixels (every mipmap level) into video memory at an area's fill point. */

#include <string.h>

extern "C" {
void *sceGeEdramGetAddr(void);
}

/* The 32 byte header of one texture in a texture file. */
struct TexHeader {
    int id;
    unsigned short clutNum;
    unsigned char clutFmt;
    unsigned char levels;
    unsigned short width;
    unsigned short height;
    unsigned char tmode;
    unsigned char format;
    unsigned short flags;
    unsigned int clutOfs;
    unsigned int clut;
    unsigned int image;
    int m28;
};

namespace RRBios {
namespace TextureManager {
class CInfo {
public:
    unsigned int clut[8] __attribute__((aligned(64)));
    TexHeader head;
    unsigned int tex[38];
    unsigned int *clutList;
    unsigned int *clutCall;
    unsigned int *texList;
    unsigned int clutData;
    unsigned int image;
    CInfo() {}
};
}
}

using namespace RRBios::TextureManager;

void GuCallList(void *list);
void GuTexMode(int format, int levels, int tmode, int swizzle);
void GuTexImage(int level, int w, int h, int bw, unsigned int addr);
void GuClutMode(int fmt, int shift, int mask, int start);
void GuClutLoad(int num, unsigned int addr);

extern signed char g_sendTexelsPer16Bytes[];
extern signed char g_uploadTexelsPer16Bytes[];

/* @implements 0x024aec us _Z16CallTextureListsPN6RRBios14TextureManager5CInfoE
   WHAT IT DOES: Has the GE run a loaded texture's palette load list and select list. */
void CallTextureLists(CInfo *info)
{
    unsigned int *q = info->clutCall;
    if (q)
        GuCallList(q);
    q = info->texList;
    if (q)
        GuCallList(q);
}

/* @implements 0x024b34 us _Z15SendFileTextureP9TexHeader
   WHAT IT DOES: Sets the GE up for a texture straight from a texture file: palette mode and
   load if it has one, then the texture mode and the address, size and buffer width of every
   mipmap level. */
void SendFileTexture(TexHeader *h)
{
    if (h->clutOfs) {
        GuClutMode(h->clutFmt, 0, 255, 0);
        GuClutLoad(h->clutNum, h->clut);
    }
    unsigned int img = h->image;
    if (!img)
        return;
    int levels = h->levels;
    int n = g_sendTexelsPer16Bytes[h->format];
    GuTexMode(h->format, levels, h->tmode, 1);
    int w = h->width;
    int ht = h->height;
    int bw = (w + n - 1) / n * n;
    unsigned int a = img;
    int tw, th;
    for (tw = 256; tw > 0; tw >>= 1)
        if (tw & (w - 1)) {
            tw <<= 1;
            break;
        }
    for (th = 256; th > 0; th >>= 1)
        if (th & (ht - 1)) {
            th <<= 1;
            break;
        }
    GuTexImage(0, tw, th, bw, img);
    int lv;
    for (lv = 0; lv < levels;) {
        bw >>= 1;
        bw = (bw + n - 1) / n * n;
        a += (w + n - 1) / n * ((ht + 7) / 8) * 128;
        lv++;
        tw >>= 1;
        th >>= 1;
        w >>= 1;
        ht >>= 1;
        GuTexImage(lv, tw, th, bw, a);
    }
}

/* @draft 0x024d24 us _Z13UploadTextureP9TexHeaderPjS1_j
   WHAT IT DOES: Copies a texture into video memory. Its palette goes to the palette area when
   one is given (a 64 byte palette, while the area has room below 0x883c0) or else to the
   texture area's fill point; its pixels, every mipmap level, follow at the texture area's fill
   point, which then moves past them. The header's palette and pixel addresses are pointed at
   the copies. Stops when the area has no room left.
   Remaining: 10 words: retail sets the level count before the test of the first copy, and in the
   level loop the trap for n of 0 comes before the copy's arguments. The loop needs a block
   boundary between the new size and the count that is gone after register allocation (a live
   test placed there moves the trap to retail's place); with the count set early it must also
   lengthen size's life by one step, or n and size swap registers. */
int UploadTexture(TexHeader *h, unsigned int *clutPos, unsigned int *pos, unsigned int end)
{
    if (h->clutOfs) {
        unsigned int *dst = 0;
        int shared = 0;
        unsigned int size = h->clutNum << 5;
        unsigned int e;
        if (clutPos) {
            if (size == 64) {
                e = *clutPos + 1024;
                if (!((unsigned int)sceGeEdramGetAddr() + 0x883c0 < e)) {
                    dst = clutPos;
                    shared = 1;
                }
            }
        }
        if (!dst) {
            e = *pos + size;
            if (!(end < e))
                dst = pos;
        }
        if (!dst)
            return 0;
        memcpy((void *)*dst, (void *)h->clutOfs, size);
        unsigned int a;
        if (h->clut == h->clutOfs) {
            a = *dst;
            h->clut = a;
        } else {
            a = *dst;
        }
        h->clutOfs = a;
        if (shared == 1)
            *dst = a + 1024;
        else
            *dst = a + size;
    }
    unsigned int img = h->image;
    if (!img)
        return 0;
    int n = g_uploadTexelsPer16Bytes[h->format];
    int w = h->width;
    int levels = h->levels;
    int ht = h->height;
    unsigned int src = img;
    int bw = w;
    bw += n;
    bw = (bw - 1) / n * n;
    int tw, th;
    for (tw = 256; tw > 0; tw >>= 1)
        if (tw & (w - 1)) {
            tw <<= 1;
            break;
        }
    for (th = 256; th > 0; th >>= 1)
        if (th & (ht - 1)) {
            th <<= 1;
            break;
        }
    unsigned int d = *pos;
    unsigned int size = (w + n - 1) / n * ((ht + 7) / 8) * 128;
    unsigned int e = d + size;
    if (end < e)
        return 0;
    int lv = 0;
    memcpy((void *)d, (void *)img, size);
    d = e;
    for (; lv < levels;) {
        w >>= 1;
        ht >>= 1;
        bw >>= 1;
        src += size;
        lv++;
        size = (w + n - 1) / n * ((ht + 7) / 8) * 128;
        if (end < d + size)
            return 0;
        memcpy((void *)d, (void *)src, size);
        d += size;
    }
    h->image = *pos;
    *pos = d;
    return 0;
}
