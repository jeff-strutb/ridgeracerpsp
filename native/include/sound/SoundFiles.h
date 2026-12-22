/* SoundFiles.h: what the sound files on the disc look like. Offsets are uint32_t and count bytes
   from the start of the file unless noted. The bank files are turned into the records of
   SoundBank.h by convert/conv_sound.c; the others hold numbers only and are used as they are. */
#ifndef RR_SOUND_SOUNDFILES_H
#define RR_SOUND_SOUNDFILES_H

#include "rr/rr_types.h"

/* ---- sound banks ---- */
/* A bank's header file (.phd, .p3d): this, `count` DiscBankTone, and in a 3D bank `count` times
   the six floats of Sound3DParams. */
typedef struct DiscBankHeader {
    char     magic[4];          /* "PHDp", in a 3D bank "P3Dp" */
    uint8_t  unk_04[2];
    uint16_t name;              /* the number the game asks for it by */
    uint16_t count;
    uint8_t  unk_0a[2];
    uint32_t size;              /* of the sample file */
} DiscBankHeader;
_Static_assert(sizeof(DiscBankHeader) == 16, "DiscBankHeader size");

/* A tone: the fields of BankTone, the sample's address still to be filled in (80 bytes). */
typedef struct DiscBankTone {
    uint8_t  head[0x34];
    uint32_t data;              /* 0 */
    int32_t  size;              /* bytes */
    uint32_t start;             /* in the sample file */
    uint8_t  tail[0x10];
} DiscBankTone;
_Static_assert(sizeof(DiscBankTone) == 80, "DiscBankTone size");

/* The sample file (.pbd): blocks of 28 samples. */
typedef struct DiscAdpcmBlock {
    uint8_t shift_filter;
    uint8_t flags;              /* bit 0: the sample ends here; 3: it goes on at the loop start;
                                   6: the loop start */
    uint8_t data[14];           /* the low four bits come first */
} DiscAdpcmBlock;
_Static_assert(sizeof(DiscAdpcmBlock) == 16, "DiscAdpcmBlock size");

/* ---- the engine and course sound records (EngineSoundData, MapDat of SoundCommonHD) ---- */
/* A sound driven by a value, mostly the engine speed (96 bytes). */
typedef struct Sample {
    uint16_t name;              /* its bank */
    uint8_t  kind;              /* what drives it, and where it is heard */
    uint8_t  nearVolume;    /* percent, by the view */
    uint8_t  farVolume;
    uint8_t  unk_05;
    uint8_t  from;              /* the limits it ramps between, 0 to 127 */
    uint8_t  to;
    int16_t  a[10];             /* the pitch curve: ten points, */
    int16_t  b[10];             /* and their values */
    int16_t  c[10];             /* the volume curve */
    int16_t  d[10];
    uint16_t restartWait;       /* frames */
    uint8_t  bySpeed;           /* its curves go by the speed, not the revs */
    uint8_t  unk_5b;
    uint8_t  volume;            /* percent */
    uint8_t  tone;
    uint16_t basePitch;
} Sample;
RR_SIZE32(Sample, 96);
RR_OFF32(Sample, a, 8);
RR_OFF32(Sample, restartWait, 88);
RR_OFF32(Sample, volume, 92);

typedef struct SampleSet {
    int16_t count;
    uint8_t unk_02[14];
    Sample  samples[];
} SampleSet;
RR_SIZE32(SampleSet, 16);

/* ---- StreamCommon ---- */
/* BgmHeader: the table of the music pack. */
typedef struct PackDataHeader {
    int32_t unk_00;
    int32_t count;
    int32_t unk_08;
    int32_t unitSize;
    int32_t offsets[];          /* of each file in the pack, in sectors of 2048 bytes */
} PackDataHeader;
RR_SIZE32(PackDataHeader, 16);

/* The table of streams kept ready in memory. The game's disc has none. */
typedef struct PreloadHeader {
    int32_t unk_00;
    int32_t count;
    int32_t unitSize;           /* bytes for each stream */
    int32_t unk_0c;
    int32_t ids[];
} PreloadHeader;
RR_SIZE32(PreloadHeader, 16);

/* DjTbl: what the DJ can say. This head, `num` DiscRadioSub, and `num` rows of `conds`
   DiscRadioCond; the scripts are where the subs say. */
typedef struct DiscRadioSub {
    uint16_t id;
    uint16_t count;             /* scripts */
    uint32_t off;               /* its scripts, from the start of the file */
} DiscRadioSub;
_Static_assert(sizeof(DiscRadioSub) == 8, "DiscRadioSub size");

typedef struct DiscRadioTable {
    uint8_t  unk_00[4];
    uint16_t num;               /* tables */
    uint16_t total;             /* scripts in all of them */
    int16_t  streams;
    uint8_t  unk_0a[12];
    int16_t  conds;             /* conditions */
    int16_t  logMax;            /* scripts remembered so as not to say them again */
    int16_t  queMax;            /* runs that may wait */
    uint8_t  unk_1c[4];
    DiscRadioSub sub[];
} DiscRadioTable;
_Static_assert(sizeof(DiscRadioTable) == 32, "DiscRadioTable size");
_Static_assert(offsetof(DiscRadioTable, conds) == 22, "DiscRadioTable.conds offset");

/* How a table answers a condition. */
typedef struct DiscRadioCond {
    int8_t  pri;                /* the smaller, the more important */
    uint8_t flags;              /* RADIO_COND_* */
} DiscRadioCond;

/* A script: what is said, in which files, and when it may be said again (48 bytes). */
typedef struct DiscRadioEnt {
    uint16_t table;             /* the table it belongs to (its id) */
    int16_t  key;               /* the script's number, sorted within its table */
    uint16_t id;                /* index into the records kept for every script */
    int16_t  cond;              /* the condition it answers */
    uint8_t  unk_08[2];
    uint8_t  nfile;             /* sound files */
    uint8_t  flag;              /* remembered when it was said */
    int16_t  next;              /* the script that follows, negative: none */
    int16_t  tabCond;           /* else the condition one is picked for, negative: none */
    uint8_t  unk_10;
    int8_t   speaker;           /* decides the stream channel */
    int8_t   prob;              /* percent, negative: all alike */
    uint8_t  max;               /* how often it may be said, 0: no limit */
    int32_t  blank;             /* silence after it, frames times 16 */
    int32_t  waitTime;          /* how long it may wait to be said, frames times 16 */
    int32_t  startDelay;
    uint16_t again;             /* tenths of a second before it may be said again */
    int8_t   spk[6];            /* the speakers it fits, -1: any */
    int16_t  file[4];
} DiscRadioEnt;
_Static_assert(sizeof(DiscRadioEnt) == 48, "DiscRadioEnt size");
_Static_assert(offsetof(DiscRadioEnt, file) == 40, "DiscRadioEnt.file offset");

/* DjDrive: where each course's corners are. */
typedef struct DiscDriveCourse {
    char     name[16];
    uint32_t corners;           /* its DiscDriveCorner entries: seven classes for each point */
    uint16_t points;
    uint8_t  unk_16[10];
} DiscDriveCourse;
_Static_assert(sizeof(DiscDriveCourse) == 32, "DiscDriveCourse size");

typedef struct DiscDrive {
    char     magic[4];          /* "Drv" */
    uint8_t  unk_04[12];
    DiscDriveCourse sub[24];
} DiscDrive;
_Static_assert(sizeof(DiscDrive) == 16 + 24 * 32, "DiscDrive size");

/* A corner for one car class. */
typedef struct DiscDriveCorner {
    int32_t startPos;           /* metres along the course */
    int32_t endPos;
    int32_t limitTime;          /* the time to beat for a good corner */
    int32_t value4;
} DiscDriveCorner;
_Static_assert(sizeof(DiscDriveCorner) == 16, "DiscDriveCorner size");

#endif
