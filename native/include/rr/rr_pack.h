/* rr_pack.h: rrdata.bin, the game's data in native form.
 *
 * convert/rrconvert.c builds the file once from the user's disc; platform/os/pack.c opens it for
 * the game. A converted file is the game's own native structs exactly as its headers declare them,
 * with real pointers between them: the supported CPUs are all 64-bit and little-endian and lay
 * structs out alike, so the game maps what the converter wrote.
 *
 * Package and file numbers are the game's own (g_packageTable and g_fileTable of BOOT.BIN), in the
 * same order; files the converter adds come after them, in package "Native".
 */
#ifndef RR_PACK_H
#define RR_PACK_H

#include "rr/rr_types.h"

/* What a file holds. Each kind's root type (what rr_pack_data returns) is named here. */
typedef enum RrKind {
    RR_KIND_RAW,            /* the disc's own bytes: a format without pointers, or plain data */
    RR_KIND_DATABASE,       /* DB, Course2D-like tables of system/DataBase.cpp: the disc's bytes */
    RR_KIND_TEXTURES,       /* a group of textures (Tex, TexVram, SwgTex, ..._swg pictures) */
    RR_KIND_PALETTES,       /* car paint palettes (Clut) */
    RR_KIND_MODEL,          /* car model (Mdl) */
    RR_KIND_COURSE_MODEL,   /* course model (Model) */
    RR_KIND_COURSE,         /* any other course file, see race/CourseFiles.h */
    RR_KIND_SWG,            /* a menu movie: SwgData */
    RR_KIND_SOUND_HEADER,   /* sound bank header (Hd, SndCnfg and the headers of SoundCommonHD) */
    RR_KIND_SOUND_DATA,     /* sound bank samples (Bd ..., and the banks of MenuDj_*): 16-bit PCM */
    RR_KIND_STREAM,         /* music files of RRP.DAT (SoundCarGet*, RallyX_BGM): lossless tracks,
                               opened with rr_pack_get. Not there when made with --no-media. */
    RR_KIND_COUNT
} RrKind;

/* ============================================================================================
   Run side (platform/os/pack.c)
   ============================================================================================ */

/* Opens the data file: path, or with NULL $RR_DATA, rrdata.bin beside the program, inside the
   application (Contents/Resources) or in the current directory. Returns 1, or 0 with the reason
   in rr_pack_error(). */
int  rr_pack_open(const char *path);
void rr_pack_close(void);
const char *rr_pack_error(void);

/* One file of the data. */
typedef struct RrPackFile {
    const char *package;
    const char *name;
    uint32_t kind;              /* RrKind */
    uint32_t disc_size;         /* the file's size on the disc, as g_fileTable has it */
    uint64_t size;              /* its converted size; 0: left out of this build */
} RrPackFile;

typedef struct RrPackPackage {
    const char *name;
    int first, last;            /* its files: first .. last - 1 */
} RrPackPackage;

int rr_pack_package_count(void);
int rr_pack_file_count(void);
const RrPackPackage *rr_pack_package(int package);
const RrPackFile *rr_pack_file(int file);

int rr_pack_find_package(const char *package);                  /* -1: there is none */
int rr_pack_find(const char *package, const char *name);        /* package NULL: the first file of
                                                                   that name; -1: there is none */
/* The file's root object, its pointers ready to use. The memory is mapped privately: writing to it
   (a texture's gpu handle, a flag) works and lasts until the program ends, and two files with the
   same content share it. Data the game changes and expects fresh after the next load wants
   rr_pack_clone. */
void *rr_pack_data(int file);
/* rr_pack_data(rr_pack_find(package, name)), NULL when there is no such file. */
void *rr_pack_get(const char *package, const char *name);

/* A private copy of the file as the disc has it, pointers and all; release it with
   rr_pack_clone_free (never free()). */
void *rr_pack_clone(int file);
void rr_pack_clone_free(void *root);

/* Whether p lies in the mapped file (nothing may be freed there). */
int rr_pack_owns(const void *p);

/* Blobs: long data that is read piece by piece, never mapped (FLAC music, movies). They hold
   exactly the bytes the converter wrote, of any length. Reading is thread safe. */
int      rr_blob_find(const char *name);                        /* -1: there is none */
int      rr_blob_count(void);
const char *rr_blob_name(int blob);
uint64_t rr_blob_size(int blob);
size_t   rr_blob_read(int blob, uint64_t offset, void *buf, size_t size);   /* bytes read */

/* ============================================================================================
   Build side (convert/): only the converter links these.
   ============================================================================================ */

typedef struct RrConv RrConv;

/* A file as the disc has it, unpacked. */
typedef struct RrcFile {
    const char *package;
    const char *name;
    int number;                 /* index in g_fileTable */
    uint32_t kind;              /* RrKind the converter takes it for */
    const uint8_t *data;
    uint32_t size;
} RrcFile;

/* Memory of the file being converted: zeroed, stays where it is, and goes into rrdata.bin. align is
   a power of two up to 64 (0: 16). */
void *rrc_alloc(RrConv *c, size_t size, size_t align);
void *rrc_memdup(RrConv *c, const void *p, size_t size, size_t align);
char *rrc_strdup(RrConv *c, const char *s);
#define RRC_NEW(c, T)       ((T *)rrc_alloc((c), sizeof(T), _Alignof(T)))
#define RRC_ARRAY(c, T, n)  ((T *)rrc_alloc((c), sizeof(T) * (size_t)(n), _Alignof(T)))

/* Sets the pointer at slot (which lies in rrc_alloc memory) to target and records it, so that the
   game finds a pointer there. target lies in memory of the same file, or is NULL. Every pointer in
   converted data must be set through this. */
void rrc_ptr(RrConv *c, void *slot, const void *target);
#define RRC_SET(c, lvalue, target)  rrc_ptr((c), &(lvalue), (target))
/* Records every pointer inside a copy (made with rrc_memdup) of n bytes that rrc_ptr had set in the
   original. */
void rrc_ptr_copy(RrConv *c, void *copy, const void *orig, size_t n);

/* One converted file: rrc_file_begin, any of the above, rrc_file_end with the root object. For the
   disc's files rrconvert.c does both around the converter functions below; a converter that makes
   files of its own (package "Native") calls them itself, outside of another file. A root of NULL,
   with nothing allocated, is a file with nothing in it: rr_pack_data gives NULL for it. */
void rrc_file_begin(RrConv *c, const char *package, const char *name, uint32_t kind);
void rrc_file_end(RrConv *c, const void *root);

/* Blobs, streamed to disk as they are written, byte for byte and of any length: one at a time, and
   also between rrc_file_begin and rrc_file_end. All audio in them is lossless (FLAC). */
void rrc_blob_begin(RrConv *c, const char *name);
void rrc_blob_write(RrConv *c, const void *p, size_t size);
void rrc_blob_end(RrConv *c);
void rrc_blob_from_disc(RrConv *c, const char *name, uint64_t disc_offset, uint64_t size);

/* The disc: files by path ("PSP_GAME/USRDIR/Data/Sound/bgm_nps_pack.bin"). */
int    rrc_disc_find(RrConv *c, const char *path, uint64_t *offset, uint64_t *size);    /* 0: none */
size_t rrc_disc_read(RrConv *c, uint64_t offset, void *buf, size_t size);
void  *rrc_disc_load(RrConv *c, const char *path, size_t *size);        /* malloc'd; NULL: none */

/* Files of RRP.DAT, unpacked. The bytes stay valid until the converter ends the package it is on;
   0 when there is none. */
int rrc_archive_file(RrConv *c, const char *package, const char *name, RrcFile *out);

/* The program on the disc: the bytes at an image address (up to the end of .data). */
const uint8_t *rrc_boot(RrConv *c, uint32_t address);

/* --no-media was given: leave music and movies out. */
int rrc_no_media(const RrConv *c);

/* How far the conversion is: part i of n of a stage. It is also where a conversion asked to stop does so. */
enum { RRC_ARCHIVE, RRC_MUSIC, RRC_MOVIES, RRC_WRITING };
void rrc_progress(RrConv *c, int stage, int i, int n, const char *name);

/* Messages. rrc_fail does not return. */
void rrc_warn(RrConv *c, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
void rrc_fail(RrConv *c, const char *fmt, ...) __attribute__((format(printf, 2, 3), noreturn));

/* Little-endian values at any alignment. */
static inline uint16_t rrc_u16(const void *p) { uint16_t v; memcpy(&v, p, 2); return v; }
static inline int16_t  rrc_s16(const void *p) { int16_t v; memcpy(&v, p, 2); return v; }
static inline uint32_t rrc_u32(const void *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static inline int32_t  rrc_s32(const void *p) { int32_t v; memcpy(&v, p, 4); return v; }
static inline float    rrc_f32(const void *p) { float v; memcpy(&v, p, 4); return v; }

/* ---- the converters: each builds the file's native objects and returns the root ---- */

/* conv_swg.c. RR_KIND_SWG. */
void *SwgData_Convert(RrConv *c, const RrcFile *in);
/* conv_sound.c. RR_KIND_SOUND_HEADER and RR_KIND_SOUND_DATA; in->package and in->name say which. */
void *rrc_conv_sound(RrConv *c, const RrcFile *in);
/* conv_stream.c. RR_KIND_STREAM: the music inside RRP.DAT (SoundCarGet*, RallyX_BGM). */
void *rrc_conv_stream(RrConv *c, const RrcFile *in);
/* conv_stream.c. bgm_nps_pack.bin into the blobs "bgm/00" to "bgm/29"; called once, after the archive, unless --no-media. */
void rrc_conv_streams(RrConv *c);
/* conv_movie.c. The .pmf movies into the blobs "movie/<name>" (the video as it is) and
   "movie/<name>/sound0"; called once, last, unless --no-media. */
void rrc_conv_movies(RrConv *c);

/* conv_tex.c. A group of textures and the palettes of a car. */
void *rrc_conv_textures(RrConv *c, const RrcFile *in);
void *rrc_conv_palettes(RrConv *c, const RrcFile *in);
/* conv_model.c. */
void *rrc_conv_model(RrConv *c, const RrcFile *in);
void *rrc_conv_course_model(RrConv *c, const RrcFile *in);
/* conv_course.c. */
void *rrc_conv_course(RrConv *c, const RrcFile *in);

/* conv_tables.c. The game's own tables as the file "Native"/"Tables", for a game built without them; called once,
   after the archive. */
void rrc_conv_tables(RrConv *c);

/* The whole conversion. Returns 1, or 0 with the reason in error and nothing left of the output. */
typedef struct RrcJob {
    const char *disc, *out;         /* the disc image, rrdata.bin; UTF-8 */
    int no_media;
    void (*progress)(void *ctx, int stage, int i, int n, const char *name);     /* may be NULL */
    void *ctx;
    const volatile int *cancel;     /* becomes nonzero to stop; may be NULL */
    char error[512];
    char summary[256];
} RrcJob;
int rrc_convert(RrcJob *job);
/* Whether a file is the disc the converter reads: 1, or 0 with the reason in error. */
int rrc_check_disc(const char *disc, char *error, size_t n);

#endif
