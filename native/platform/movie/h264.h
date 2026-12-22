/* h264.h: a decoder for H.264 / AVC video (ITU-T H.264), written from the standard.
 *
 * It plays the disc's own movie streams and covers the Baseline profile without its error tools (slice
 * groups, arbitrary slice order, redundant slices) and all of the Main profile: 8 bits, 4:2:0,
 * progressive and interlaced. The arithmetic is all integer, so every machine makes the same pictures.
 *
 * One access unit goes in at a time (start codes included), then the pictures that are ready come out:
 *
 *     h264_decode(dec, unit, size, pts);
 *     while (h264_next_frame(dec, &frame))
 *         show(&frame);
 *
 * and after the last unit h264_flush and the same loop once more.
 */
#ifndef RR_H264_H
#define RR_H264_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define H264_ERR_DATA        (-1)   /* damaged, truncated or not allowed by the standard */
#define H264_ERR_UNSUPPORTED (-2)   /* a profile or tool outside the scope above */
#define H264_ERR_MEMORY      (-3)

typedef struct H264Dec H264Dec;

typedef struct H264Frame {
    const uint8_t *y, *u, *v;       /* the planes, already moved to the first visible sample */
    int            stride_y, stride_c;
    int            width, height;   /* the visible luma size */
    int64_t        pts;             /* what h264_decode was given with this picture */
    bool           full_range;      /* luma 0 to 255 instead of 16 to 235 */
    int            matrix;          /* matrix_coefficients: 1 BT.709, 5 or 6 BT.601, 2 not said */
} H264Frame;

H264Dec *h264_open(void);           /* NULL: no memory */
void     h264_close(H264Dec *d);

/* Decodes one access unit (Annex B). 0: done, below 0: one of the errors above. A damaged picture still
   comes out, with what could not be decoded taken from the picture before it. Decoding starts at the
   first key picture: an IDR, or a picture with a recovery point. Units before it return 0 and give no
   picture. */
int  h264_decode(H264Dec *d, const uint8_t *access_unit, size_t size, int64_t pts);

/* 1: the next picture in display order, valid until the next call of any function here. 0: none ready. */
int  h264_next_frame(H264Dec *d, H264Frame *out);

/* End of the stream: makes the pictures still held back for reordering ready. */
void h264_flush(H264Dec *d);

/* Forgets every picture, for a loop or a seek. The next unit should be a key picture. The parameter sets
   are kept. */
void h264_reset(H264Dec *d);

#endif

/* ------------------------------------------------------------------------------------------------
   What the decoder's own files (h264*.c) share. They define H264_PRIVATE before including this header.
   ------------------------------------------------------------------------------------------------ */
#if defined(H264_PRIVATE) && !defined(RR_H264_PRIVATE_H)
#define RR_H264_PRIVATE_H

#define H264_CTX_COUNT  399     /* CABAC contexts of the Main profile */
#define H264_MAX_REFS   32      /* entries of a reference list (fields) */
#define H264_MAX_DPB    16
#define H264_POOL       40      /* frames: 16 references, the one being decoded and those waiting to be shown */
#define H264_MAX_MB_W   256
#define H264_MAX_MB_H   256
#define H264_MAX_MBS    36864   /* level 5.1 */
#define H264_PAD        16      /* zero bytes after the bit reader's data */

/* Which part of a frame: also what a field picture is, and which fields of a frame are references. */
enum { H264_TOP = 1, H264_BOTTOM = 2, H264_FRAME = 3 };

enum { H264_SLICE_P = 0, H264_SLICE_B = 1, H264_SLICE_I = 2 };

/* ---- h264_headers.c: bits, parameter sets, slice headers ---- */

/* Reads the payload of a NAL unit whose emulation prevention bytes are gone. Past the end it gives zeros
   and sets over. */
typedef struct H264Bits {
    const uint8_t *data;        /* followed by H264_PAD zero bytes */
    size_t         pos, end;    /* in bits */
    size_t         stop;        /* position of the stop bit that closes the payload */
    bool           over;
} H264Bits;

static inline uint32_t h264_peek32(const H264Bits *b)
{
    const uint8_t *p = b->data + (b->pos >> 3);
    uint64_t v = ((uint64_t)p[0] << 32) | ((uint64_t)p[1] << 24) | ((uint64_t)p[2] << 16)
               | ((uint64_t)p[3] << 8) | p[4];
    return (uint32_t)(v >> (8 - (b->pos & 7)));
}

static inline void h264_skip(H264Bits *b, unsigned n)
{
    if (n > b->end - b->pos) {
        b->pos = b->end;
        b->over = true;
    } else {
        b->pos += n;
    }
}

/* n: 0 to 32 */
static inline uint32_t h264_u(H264Bits *b, unsigned n)
{
    if (n == 0)
        return 0;
    if (n > b->end - b->pos) {
        b->pos = b->end;
        b->over = true;
        return 0;
    }
    uint32_t v = h264_peek32(b) >> (32 - n);
    b->pos += n;
    return v;
}

uint32_t h264_ue(H264Bits *b);
int32_t  h264_se(H264Bits *b);
static inline bool h264_more_data(const H264Bits *b) { return b->pos < b->stop; }

typedef struct H264Sps {
    bool     valid;
    int      profile, level;
    bool     constraint3;
    int      log2_max_frame_num;
    int      poc_type;
    int      log2_max_poc_lsb;
    bool     delta_pic_order_always_zero;
    int32_t  offset_for_non_ref_pic, offset_for_top_to_bottom;
    int      num_ref_frames_in_poc_cycle;
    int32_t  offset_for_ref_frame[255];
    int      num_ref_frames;
    bool     gaps_allowed;
    int      mb_w, mb_h;                    /* of a frame */
    bool     frame_mbs_only, mbaff, direct_8x8_inference;
    int      crop_left, crop_right, crop_top, crop_bottom;  /* in luma samples */
    bool     full_range;
    int      matrix;
    int      reorder;                       /* pictures that may come before one shown earlier; -1 not said */
    int      dpb_size;                      /* frames */
} H264Sps;

typedef struct H264Pps {
    bool valid;
    int  sps_id;
    bool cabac;
    bool pic_order_present;
    int  num_ref_idx[2];
    bool weighted_pred;
    int  weighted_bipred;
    int  init_qp;
    int  chroma_qp_offset[2];
    bool deblocking_control;
    bool constrained_intra_pred;
    bool redundant_pic_cnt_present;
    int  error;                             /* H264_ERR_UNSUPPORTED: it uses a tool that is not covered */
} H264Pps;

typedef struct H264Weight {
    int16_t w[3], o[3];                     /* Y, Cb, Cr */
} H264Weight;

typedef struct H264Mmco {
    uint8_t  op;
    uint32_t arg, arg2;
} H264Mmco;

typedef struct H264RefMod {
    uint8_t  op;
    uint32_t arg;
} H264RefMod;

typedef struct H264SliceHeader {
    int      nal_ref_idc;
    bool     idr;
    uint32_t first_mb;                      /* mbaff: number of the pair */
    int      type;
    int      pps_id;
    int      frame_num;
    bool     field_pic, bottom;
    int      structure;                     /* H264_TOP, H264_BOTTOM or H264_FRAME */
    uint32_t idr_pic_id;
    int      poc_lsb;
    int32_t  delta_poc_bottom, delta_poc[2];
    int      redundant_pic_cnt;
    bool     direct_spatial;
    int      num_ref_idx[2];
    int      num_mods[2];
    H264RefMod mods[2][66];
    int      luma_log2_wd, chroma_log2_wd;
    H264Weight weight[2][H264_MAX_REFS];
    bool     no_output_of_prior_pics, long_term_reference;
    bool     adaptive_marking;
    int      num_mmco;
    H264Mmco mmco[66];
    int      cabac_init_idc;
    int      qp;
    int      disable_deblock;
    int      alpha_offset, beta_offset;
} H264SliceHeader;

/* These return 0 or an error. */
int h264_parse_sps(H264Bits *b, H264Sps *sps, int *id);
int h264_parse_pps(H264Bits *b, H264Pps *pps, int *id);
int h264_parse_slice_header(H264Bits *b, int nal_type, int nal_ref_idc, const H264Sps *sps_table,
                            const H264Pps *pps_table, H264SliceHeader *h);

/* ---- pictures ---- */

/* The motion of one macroblock, kept with its picture for direct prediction from it later. 4x4 blocks are
   in raster order; ref and pic are per 8x8 block. */
typedef struct H264Motion {
    int16_t mv[2][16][2];
    int8_t  ref[2][4];                      /* index in the reference list, -1 not used */
    int16_t pic[2][4];                      /* the picture it means: H264Frame number * 4 + part, or -1 */
    bool    field;                          /* a field macroblock, or in a field picture */
} H264Motion;

/* A frame, two fields of a frame, or a single field. Macroblock data is stored by "slot": the frame's rows
   of macroblocks. The macroblocks of a top field have the even rows and those of a bottom field the odd
   ones, whether from two field pictures or from a field pair of an MBAFF frame. */
typedef struct H264Picture {
    int         index;                      /* place in the pool */
    uint8_t    *memory;
    uint8_t    *plane[3];
    int         stride[3];
    int         mb_w, mb_h;
    H264Motion *motion;

    uint8_t     fields;                     /* the fields decoded so far */
    uint8_t     ref_short, ref_long;        /* the fields marked as references */
    int         frame_num, frame_num_wrap, long_idx;
    int32_t     poc[2];
    bool        mbaff;
    bool        broken;                     /* made from references that were never there */
    bool        waiting;                    /* still to be put in the output queue */
    bool        queued;                     /* in the output queue, or handed out */

    int64_t     pts;
    int         crop_x, crop_y, width, height;
    bool        full_range;
    int         matrix;
} H264Picture;

typedef struct H264Ref {
    H264Picture *pic;
    int          structure;
} H264Ref;

static inline int32_t h264_ref_poc(H264Ref r)
{
    if (r.structure == H264_TOP)
        return r.pic->poc[0];
    if (r.structure == H264_BOTTOM)
        return r.pic->poc[1];
    return r.pic->poc[0] < r.pic->poc[1] ? r.pic->poc[0] : r.pic->poc[1];
}
static inline int h264_ref_id(H264Ref r) { return r.pic->index * 4 + r.structure; }

/* ---- macroblocks ---- */

enum { H264_MB_INTER, H264_MB_I4x4, H264_MB_I16x16, H264_MB_PCM };

/* Bits of H264Mb.coded: blocks 0 to 15 luma in raster order, then these. */
enum { H264_CODED_CB = 16, H264_CODED_CR = 20, H264_CODED_LUMA_DC = 24, H264_CODED_CB_DC = 25, H264_CODED_CR_DC = 26 };

/* What later macroblocks and the deblocking filter need to know of one. */
typedef struct H264Mb {
    int32_t  slice;                         /* number in the picture, -1 not decoded */
    uint8_t  kind;
    bool     field;
    bool     skip;
    bool     direct;                        /* B_Skip or B_Direct_16x16 */
    uint8_t  cbp;                           /* luma in bits 0 to 3, chroma (0 to 2) from bit 4 */
    uint8_t  chroma_mode;
    int8_t   qp;                            /* as the deblocking filter takes it: 0 for PCM */
    uint8_t  total[24];                     /* coefficients per block: 16 luma, 4 Cb, 4 Cr (CAVLC) */
    uint32_t coded;                         /* blocks with coefficients */
    int8_t   intra4x4[16];
    int8_t   ref_coded[2][4];               /* reference index as sent; 0 for direct and unused (CABAC) */
    int16_t  mvd[2][16][2];                 /* (CABAC) */
} H264Mb;

/* The deblocking parameters of a slice, needed once its picture is complete. */
typedef struct H264SliceInfo {
    int8_t disable_deblock;
    int8_t alpha_offset, beta_offset;
    int8_t chroma_qp_offset[2];
} H264SliceInfo;

typedef struct H264Cabac {
    uint32_t range, offset;
    uint8_t  state[H264_CTX_COUNT];         /* probability state * 2 + most probable symbol */
} H264Cabac;

struct H264Dec {
    H264Sps  sps_table[32];
    H264Pps  pps_table[256];

    /* The picture being decoded. */
    H264Sps  sps;                           /* a copy, so that new parameter sets cannot disturb it */
    H264Pps  pps;                           /* of the current slice */
    bool     sps_active;
    H264SliceHeader sh;
    H264Picture *cur;
    int      structure;                     /* the part of cur being decoded */
    bool     in_picture;
    H264SliceHeader first_sh;               /* the first slice header of this picture */
    int      mbs_decoded;
    bool     has_error;

    H264Picture pool[H264_POOL];
    H264Picture missing;                    /* a grey picture in place of references that are not there */
    H264Mb  *mb;                            /* by slot */
    int      mb_count;                      /* of a frame */
    H264SliceInfo *slices;
    int      num_slices, max_slices;

    /* Starting. */
    bool     synced;
    bool     recovering;                    /* started at a recovery point: broken pictures are not shown */
    int      recovery_frame_cnt;            /* from the SEI of this unit, -1 none */
    int      recovery_frame_num;            /* -1: none to come */

    /* Picture order count and frame number of the pictures before. */
    int32_t  poc_msb;                       /* of the current picture */
    int32_t  prev_poc_msb;
    int32_t  prev_poc_lsb;
    int      prev_ref_frame_num;            /* -1: no picture yet */
    int      prev_frame_num;
    int32_t  prev_frame_num_offset;
    int32_t  frame_num_offset;
    int      max_long_idx;                  /* largest long-term index allowed, -1 none */
    bool     mmco5;                         /* the current picture made all others unused */

    /* Output. */
    H264Picture *queue[H264_POOL];
    int      queue_len;
    H264Picture *handed_out;

    /* The slice. */
    int32_t  slice_id;
    H264Bits bits;
    H264Cabac cabac;
    H264Ref  list[2][H264_MAX_REFS];
    H264Ref  field_list[2][2][2 * H264_MAX_REFS];  /* MBAFF: [parity of the macroblock][list] */
    int      col_parity;                    /* which field of the first list 1 entry is nearer */
    int      qp, last_dqp;
    int      chroma_qp[2];
    int      skip_run;                      /* CAVLC, -1 to be read */

    /* The macroblock. */
    int      mb_x, mb_y, slot;              /* mb_y: slot row */
    bool     mb_field;                      /* in a field picture or a field pair */
    H264Mb  *cur_mb;
    H264Motion *cur_motion;
    uint8_t *dst[3];
    int      dst_stride[3];                 /* doubled for field macroblocks */
    /* Neighbours: slots, -1 not available. The left ones by row -1 to 15, with the luma row in it. */
    int      left_slot[17];
    uint8_t  left_row[17];
    int      top_slot, topright_slot;

    int16_t  coef[24][16];                  /* levels, by block (16 luma in raster order, Cb, Cr) and raster position */
    int16_t  luma_dc[16];
    int16_t  chroma_dc[2][4];
    uint32_t coef_blocks;                   /* blocks of coef that have any */

    uint8_t *rbsp;                          /* the unit without its emulation prevention bytes */
    size_t   rbsp_size;
    uint16_t token_vlc[3][65536];           /* coeff_token by the next 16 bits: length << 8 | total << 2 | ones */
};

/* ---- h264_refs.c: reference pictures, order and output ---- */
H264Picture *h264_picture_get(H264Dec *d);              /* a free picture of the active size, or NULL */
void h264_picture_order(H264Dec *d, int32_t poc[2]);    /* picture order count of the picture sh starts */
int  h264_fill_frame_num_gap(H264Dec *d);               /* stands in for pictures that were left out or lost */
H264Picture *h264_latest_reference(H264Dec *d);         /* in decoding order, or NULL */
void h264_picture_copy(H264Picture *to, const H264Picture *from);
void h264_build_ref_lists(H264Dec *d);
void h264_mark_references(H264Dec *d);                  /* after a reference picture */
void h264_output_picture(H264Dec *d, H264Picture *p);   /* after a whole frame: p waits for its turn */
void h264_output_all(H264Dec *d);
void h264_drop_references(H264Dec *d);
int  h264_picture_alloc(H264Picture *p, int mb_w, int mb_h);
void h264_picture_free(H264Picture *p);
void h264_picture_grey(H264Picture *p);

/* How far the current picture is on the way from r0 to r1, in 1/256 (8.4.1.2.3). false: no scaling, because
   one of them is long-term or both have the same time. */
bool h264_time_scale(int32_t cur_poc, H264Ref r0, H264Ref r1, int *scale);
/* Picture order count of the field or frame the current macroblock belongs to. */
int32_t h264_mb_poc(const H264Dec *d);

/* ---- h264_cabac.c, h264_cavlc.c: the two entropy coders ---- */
#define H264_BAD_MVD INT32_MAX
int  h264_cabac_slice_start(H264Dec *d);
int  h264_cabac_start(H264Dec *d);                      /* also behind the samples of a PCM macroblock */
bool h264_cabac_bit(H264Dec *d, int ctx);
bool h264_cabac_terminate(H264Dec *d);
bool h264_cabac_skip_flag(H264Dec *d);
bool h264_cabac_field_flag(H264Dec *d);
int  h264_cabac_mb_type(H264Dec *d);                    /* numbered as the standard's tables of the slice type */
int  h264_cabac_sub_mb_type(H264Dec *d);
int  h264_cabac_ref_idx(H264Dec *d, int list, int blk);
int  h264_cabac_mvd(H264Dec *d, int list, int blk, int comp);  /* or H264_BAD_MVD */
int  h264_cabac_intra4x4_mode(H264Dec *d);              /* -1: the predicted one */
int  h264_cabac_chroma_mode(H264Dec *d);
int  h264_cabac_cbp(H264Dec *d);
int  h264_cabac_qp_delta(H264Dec *d);
int  h264_cabac_residual(H264Dec *d);                   /* every block of cur_mb's cbp, into coef and the DC arrays */

void h264_cavlc_init(H264Dec *d);
int  h264_cavlc_residual(H264Dec *d);

/* ---- h264_mb.c: slice data, macroblocks, motion vector prediction ---- */
int  h264_decode_slice_data(H264Dec *d);

/* The 4x4 block to the left of or above block blk (raster) of the current macroblock, in it or in the
   macroblock next to it. */
typedef struct H264Near {
    const H264Mb *mb;       /* NULL: not available */
    int           slot;
    int           blk;
} H264Near;
H264Near h264_near_left(const H264Dec *d, int blk);
H264Near h264_near_top(const H264Dec *d, int blk);

/* ---- h264_pred.c: samples ---- */
bool h264_intra4x4(uint8_t *dst, int stride, int mode, bool left, bool top, bool topright, bool topleft);
bool h264_intra16x16(uint8_t *dst, int stride, int mode, bool left, bool top, bool topleft);
bool h264_intra_chroma(uint8_t *dst, int stride, int mode, const bool left[2], bool top, bool topleft);
void h264_add_4x4(uint8_t *dst, int stride, int16_t *coef, int qp, bool dc_ready);
void h264_luma_dc(int16_t dc[16], int qp, int16_t coef[16][16]);
void h264_chroma_dc(int16_t dc[4], int qp, int16_t coef[4][16]);
void h264_predict_inter(H264Dec *d);

/* ---- h264_deblock.c ---- */
void h264_deblock_picture(H264Dec *d);

/* ---- h264_tables.c ---- */
extern const uint8_t h264_scan4x4[2][16];
extern const uint8_t h264_blk_raster[16];
extern const uint8_t h264_chroma_qp[52];
extern const uint8_t h264_alpha[52], h264_beta[52], h264_tc0[52][3];
extern const uint8_t h264_cbp_code[2][48];
extern const uint8_t h264_coeff_token_len[3][4 * 17], h264_coeff_token_bits[3][4 * 17];
extern const uint8_t h264_chroma_dc_token_len[4 * 5], h264_chroma_dc_token_bits[4 * 5];
extern const uint8_t h264_total_zeros_len[15][16], h264_total_zeros_bits[15][16];
extern const uint8_t h264_chroma_dc_zeros_len[3][4], h264_chroma_dc_zeros_bits[3][4];
extern const uint8_t h264_run_len[7][15], h264_run_bits[7][15];
extern const uint8_t h264_cabac_range[64][4], h264_cabac_next_lps[64];
extern const int8_t  h264_cabac_init[4][H264_CTX_COUNT][2];

static inline int h264_clip(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline uint8_t h264_pixel(int v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }
static inline int h264_median(int a, int b, int c)
{
    int lo = a < b ? a : b, hi = a < b ? b : a;
    return c < lo ? lo : c > hi ? hi : c;
}

#endif
