/* pack_format.h: how rrdata.bin is laid out. Written by convert/rrconvert.c, read by os/pack.c.
 *
 * Header, the bodies (converted files), the tables, then the blobs. Only the header and the bodies
 * are mapped; the tables are read into memory and the blobs are read piece by piece, so the file may
 * be much larger than the memory. Every offset and size is 64-bit.
 *
 * A body starts at a multiple of 64 bytes. A pointer inside a body is stored as the target's offset
 * from the body's start, and the body's list of relocations names every slot that holds one. Files
 * with the same content share a body. */
#ifndef RR_PACK_FORMAT_H
#define RR_PACK_FORMAT_H

#include "rr/rr_types.h"

#define PACK_MAGIC      "RRDATA\r\n"
#define PACK_VERSION    2u
#define PACK_ALIGN      64u

typedef struct PackHeader {
    char magic[8];
    uint32_t version;
    uint32_t layout;            /* PACK_LAYOUT of the headers it was built with */
    uint32_t packages, files, bodies, blobs;
    uint64_t mapped;            /* the header and the bodies: the part of the file that is mapped */
    uint64_t package_table, file_table, body_table, blob_table;
    uint64_t strings, strings_size;
    uint64_t relocs, reloc_count;       /* uint32_t each */
    uint64_t size;              /* of the whole file */
    uint32_t complete;          /* 1: written last, when everything else is there */
    uint32_t pad;
} PackHeader;

typedef struct PackPackage {
    uint32_t name;              /* offset in the strings */
    int32_t first, last;
} PackPackage;

typedef struct PackEntry {
    uint32_t package, name;     /* offsets in the strings */
    uint32_t kind;
    uint32_t disc_size;
    uint32_t body;              /* PACK_NO_BODY: left out of this build (music with --no-media) */
} PackEntry;
#define PACK_NO_BODY 0xffffffffu

typedef struct PackBody {
    uint64_t offset;
    uint64_t size;
    uint64_t root;              /* offset of the root object in the body */
    uint64_t reloc_first;
    uint64_t reloc_count;       /* a body with pointers is smaller than 4 GB */
} PackBody;

typedef struct PackBlob {
    uint32_t name, pad;
    uint64_t offset, size;
} PackBlob;

/* A check that the game and the converter were built from the same graphics records. */
#define PACK_LAYOUT ((uint32_t)(sizeof(GfxVtx) + sizeof(GfxMesh) * 251u + sizeof(GfxTexture) * 65521u \
                                + sizeof(GfxPalette) * 4093u + sizeof(void *) * 1048573u))

#endif
