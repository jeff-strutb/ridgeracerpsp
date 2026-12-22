/* Bits, parameter sets and slice headers (clauses 7.3.2, 7.3.3, 9.1 and annex E). */
#define H264_PRIVATE
#include "h264.h"

#include <string.h>

/* ue(v): zeros, a one, then as many bits as there were zeros. */
uint32_t h264_ue(H264Bits *b)
{
    uint32_t next = h264_peek32(b);
    if (next & 0x80000000u) {
        h264_skip(b, 1);
        return 0;
    }
    int zeros = 0;
    while (zeros < 32 && !(next & (0x80000000u >> zeros)))
        zeros++;
    if (zeros == 32) {
        b->over = true;                     /* no value of H.264 is that long */
        b->pos = b->end;
        return 0;
    }
    h264_skip(b, (unsigned)zeros + 1);
    return ((uint32_t)1 << zeros) - 1 + h264_u(b, (unsigned)zeros);
}

/* se(v): 0, 1, -1, 2, -2 ... */
int32_t h264_se(H264Bits *b)
{
    uint32_t k = h264_ue(b);
    return k & 1 ? (int32_t)(k / 2) + 1 : -(int32_t)(k / 2);
}

/* Table A-1: macroblocks the decoded picture buffer holds at each level. */
static int max_dpb_mbs(int level, bool level_1b)
{
    if (level_1b || level <= 10) return 396;
    if (level <= 11) return 900;
    if (level <= 20) return 2376;
    if (level <= 21) return 4752;
    if (level <= 30) return 8100;
    if (level <= 31) return 18000;
    if (level <= 32) return 20480;
    if (level <= 41) return 32768;
    if (level <= 42) return 34816;
    if (level <= 50) return 110400;
    if (level <= 52) return 184320;
    return 696320;
}

static int skip_hrd(H264Bits *b)
{
    uint32_t count = h264_ue(b) + 1;
    if (count > 32)
        return H264_ERR_DATA;
    h264_skip(b, 8);                        /* bit_rate_scale, cpb_size_scale */
    for (uint32_t i = 0; i < count; i++) {
        h264_ue(b);                         /* bit_rate_value_minus1 */
        h264_ue(b);                         /* cpb_size_value_minus1 */
        h264_skip(b, 1);                    /* cbr_flag */
    }
    h264_skip(b, 20);                       /* lengths of the delays */
    return 0;
}

static int parse_vui(H264Bits *b, H264Sps *s)
{
    if (h264_u(b, 1)) {                     /* aspect_ratio_info_present_flag */
        if (h264_u(b, 8) == 255)            /* Extended_SAR */
            h264_skip(b, 32);
    }
    if (h264_u(b, 1))                       /* overscan_info_present_flag */
        h264_skip(b, 1);
    if (h264_u(b, 1)) {                     /* video_signal_type_present_flag */
        h264_skip(b, 3);
        s->full_range = h264_u(b, 1);
        if (h264_u(b, 1)) {                 /* colour_description_present_flag */
            h264_skip(b, 16);
            s->matrix = (int)h264_u(b, 8);
        }
    }
    if (h264_u(b, 1)) {                     /* chroma_loc_info_present_flag */
        h264_ue(b);
        h264_ue(b);
    }
    if (h264_u(b, 1))                       /* timing_info_present_flag */
        h264_skip(b, 65);
    bool nal_hrd = h264_u(b, 1);
    if (nal_hrd && skip_hrd(b))
        return H264_ERR_DATA;
    bool vcl_hrd = h264_u(b, 1);
    if (vcl_hrd && skip_hrd(b))
        return H264_ERR_DATA;
    if (nal_hrd || vcl_hrd)
        h264_skip(b, 1);                    /* low_delay_hrd_flag */
    h264_skip(b, 1);                        /* pic_struct_present_flag */
    if (h264_u(b, 1)) {                     /* bitstream_restriction_flag */
        h264_skip(b, 1);
        h264_ue(b);                         /* max_bytes_per_pic_denom */
        h264_ue(b);                         /* max_bits_per_mb_denom */
        h264_ue(b);                         /* log2_max_mv_length_horizontal */
        h264_ue(b);                         /* log2_max_mv_length_vertical */
        uint32_t reorder = h264_ue(b), buffering = h264_ue(b);
        if (buffering > H264_MAX_DPB || reorder > buffering)
            return H264_ERR_DATA;
        s->reorder = (int)reorder;
        s->dpb_size = (int)buffering;
    }
    return 0;
}

int h264_parse_sps(H264Bits *b, H264Sps *s, int *id)
{
    memset(s, 0, sizeof *s);
    s->matrix = 2;
    s->reorder = -1;
    s->profile = (int)h264_u(b, 8);
    uint32_t constraints = h264_u(b, 8);
    s->level = (int)h264_u(b, 8);
    s->constraint3 = constraints & 0x10;
    uint32_t sps_id = h264_ue(b);
    if (sps_id > 31 || b->over)
        return H264_ERR_DATA;
    *id = (int)sps_id;
    /* Baseline, Main, or a stream of another profile that says it also keeps to one of these. */
    if (s->profile != 66 && s->profile != 77 && !(s->profile == 88 && (constraints & 0xc0)))
        return H264_ERR_UNSUPPORTED;

    uint32_t v = h264_ue(b);
    if (v > 12)
        return H264_ERR_DATA;
    s->log2_max_frame_num = (int)v + 4;
    v = h264_ue(b);
    if (v > 2)
        return H264_ERR_DATA;
    s->poc_type = (int)v;
    if (s->poc_type == 0) {
        v = h264_ue(b);
        if (v > 12)
            return H264_ERR_DATA;
        s->log2_max_poc_lsb = (int)v + 4;
    } else if (s->poc_type == 1) {
        s->delta_pic_order_always_zero = h264_u(b, 1);
        s->offset_for_non_ref_pic = h264_se(b);
        s->offset_for_top_to_bottom = h264_se(b);
        v = h264_ue(b);
        if (v > 255)
            return H264_ERR_DATA;
        s->num_ref_frames_in_poc_cycle = (int)v;
        for (uint32_t i = 0; i < v; i++)
            s->offset_for_ref_frame[i] = h264_se(b);
    }
    v = h264_ue(b);
    if (v > H264_MAX_DPB)
        return H264_ERR_DATA;
    s->num_ref_frames = (int)v;
    s->gaps_allowed = h264_u(b, 1);
    uint32_t w = h264_ue(b), h = h264_ue(b);
    s->frame_mbs_only = h264_u(b, 1);
    if (w >= H264_MAX_MB_W || h >= H264_MAX_MB_H)
        return H264_ERR_UNSUPPORTED;
    s->mb_w = (int)w + 1;
    s->mb_h = ((int)h + 1) * (s->frame_mbs_only ? 1 : 2);
    if (s->mb_h > H264_MAX_MB_H || s->mb_w * s->mb_h > H264_MAX_MBS)
        return H264_ERR_UNSUPPORTED;
    if (!s->frame_mbs_only)
        s->mbaff = h264_u(b, 1);
    s->direct_8x8_inference = h264_u(b, 1);
    if (!s->frame_mbs_only && !s->direct_8x8_inference)
        return H264_ERR_DATA;
    if (h264_u(b, 1)) {                     /* frame_cropping_flag */
        uint32_t c[4];
        for (int i = 0; i < 4; i++) {
            c[i] = h264_ue(b);
            if (c[i] > 4096)
                return H264_ERR_DATA;
        }
        int unit_y = s->frame_mbs_only ? 2 : 4;
        s->crop_left = (int)c[0] * 2;
        s->crop_right = (int)c[1] * 2;
        s->crop_top = (int)c[2] * unit_y;
        s->crop_bottom = (int)c[3] * unit_y;
        if (s->crop_left + s->crop_right >= s->mb_w * 16 || s->crop_top + s->crop_bottom >= s->mb_h * 16)
            return H264_ERR_DATA;
    }

    s->dpb_size = -1;
    if (h264_u(b, 1)) {                     /* vui_parameters_present_flag */
        int err = parse_vui(b, s);
        if (err)
            return err;
    }
    if (b->over)
        return H264_ERR_DATA;
    if (s->dpb_size < 0) {
        bool level_1b = s->level == 11 && s->constraint3;
        s->dpb_size = max_dpb_mbs(s->level, level_1b) / (s->mb_w * s->mb_h);
        if (s->dpb_size > H264_MAX_DPB)
            s->dpb_size = H264_MAX_DPB;
    }
    if (s->dpb_size < s->num_ref_frames)
        s->dpb_size = s->num_ref_frames;
    if (s->dpb_size < 1)
        s->dpb_size = 1;
    if (s->poc_type == 2)
        s->reorder = 0;                     /* its display order is the decoding order */
    s->valid = true;
    return 0;
}

int h264_parse_pps(H264Bits *b, H264Pps *p, int *id)
{
    memset(p, 0, sizeof *p);
    uint32_t pps_id = h264_ue(b), sps_id = h264_ue(b);
    if (pps_id > 255 || sps_id > 31 || b->over)
        return H264_ERR_DATA;
    *id = (int)pps_id;
    p->sps_id = (int)sps_id;
    p->cabac = h264_u(b, 1);
    p->pic_order_present = h264_u(b, 1);
    if (h264_ue(b) > 0)                     /* num_slice_groups_minus1: flexible macroblock order */
        return H264_ERR_UNSUPPORTED;
    for (int i = 0; i < 2; i++) {
        uint32_t n = h264_ue(b);
        if (n > 31)
            return H264_ERR_DATA;
        p->num_ref_idx[i] = (int)n + 1;
    }
    p->weighted_pred = h264_u(b, 1);
    p->weighted_bipred = (int)h264_u(b, 2);
    int32_t qp = h264_se(b);
    h264_se(b);                             /* pic_init_qs, for SP and SI slices */
    int32_t offset = h264_se(b);
    if (p->weighted_bipred > 2 || qp < -26 || qp > 25 || offset < -12 || offset > 12)
        return H264_ERR_DATA;
    p->init_qp = 26 + qp;
    p->chroma_qp_offset[0] = p->chroma_qp_offset[1] = offset;
    p->deblocking_control = h264_u(b, 1);
    p->constrained_intra_pred = h264_u(b, 1);
    p->redundant_pic_cnt_present = h264_u(b, 1);
    if (b->over)
        return H264_ERR_DATA;
    if (h264_more_data(b))                  /* 8x8 transforms and scaling lists: the High profile's */
        return H264_ERR_UNSUPPORTED;
    p->valid = true;
    return 0;
}

static int parse_ref_mods(H264Bits *b, H264SliceHeader *h, int list)
{
    h->num_mods[list] = 0;
    if (!h264_u(b, 1))                      /* ref_pic_list_modification_flag */
        return 0;
    for (;;) {
        uint32_t op = h264_ue(b);
        if (op == 3)
            return 0;
        if (op > 3 || b->over || h->num_mods[list] == 66)
            return H264_ERR_DATA;
        H264RefMod *m = &h->mods[list][h->num_mods[list]++];
        m->op = (uint8_t)op;
        m->arg = h264_ue(b);
    }
}

static int parse_weights(H264Bits *b, H264SliceHeader *h)
{
    uint32_t luma_wd = h264_ue(b), chroma_wd = h264_ue(b);
    if (luma_wd > 7 || chroma_wd > 7)
        return H264_ERR_DATA;
    h->luma_log2_wd = (int)luma_wd;
    h->chroma_log2_wd = (int)chroma_wd;
    int lists = h->type == H264_SLICE_B ? 2 : 1;
    for (int l = 0; l < lists; l++) {
        for (int i = 0; i < h->num_ref_idx[l]; i++) {
            H264Weight *w = &h->weight[l][i];
            w->w[0] = (int16_t)(1 << luma_wd);
            w->w[1] = w->w[2] = (int16_t)(1 << chroma_wd);
            w->o[0] = w->o[1] = w->o[2] = 0;
            for (int chroma = 0; chroma < 2; chroma++) {
                if (!h264_u(b, 1))          /* luma_weight_flag, then chroma_weight_flag */
                    continue;
                for (int k = chroma; k <= 2 * chroma; k++) {
                    int32_t weight = h264_se(b), offset = h264_se(b);
                    if (weight < -128 || weight > 127 || offset < -128 || offset > 127)
                        return H264_ERR_DATA;
                    w->w[k] = (int16_t)weight;
                    w->o[k] = (int16_t)offset;
                }
            }
        }
    }
    return 0;
}

static int parse_marking(H264Bits *b, H264SliceHeader *h)
{
    if (h->idr) {
        h->no_output_of_prior_pics = h264_u(b, 1);
        h->long_term_reference = h264_u(b, 1);
        return 0;
    }
    h->adaptive_marking = h264_u(b, 1);
    if (!h->adaptive_marking)
        return 0;
    for (;;) {
        uint32_t op = h264_ue(b);
        if (op == 0)
            return b->over ? H264_ERR_DATA : 0;
        if (op > 6 || b->over || h->num_mmco == 66)
            return H264_ERR_DATA;
        H264Mmco *m = &h->mmco[h->num_mmco++];
        m->op = (uint8_t)op;
        if (op != 5)
            m->arg = h264_ue(b);
        if (op == 3)
            m->arg2 = h264_ue(b);
    }
}

int h264_parse_slice_header(H264Bits *b, int nal_type, int nal_ref_idc, const H264Sps *sps_table,
                            const H264Pps *pps_table, H264SliceHeader *h)
{
    memset(h, 0, sizeof *h);
    h->nal_ref_idc = nal_ref_idc;
    h->idr = nal_type == 5;
    h->first_mb = h264_ue(b);
    uint32_t type = h264_ue(b), pps_id = h264_ue(b);
    if (type > 9 || pps_id > 255 || b->over)
        return H264_ERR_DATA;
    h->type = (int)(type % 5);
    if (h->type > H264_SLICE_I)
        return H264_ERR_UNSUPPORTED;        /* SP and SI */
    h->pps_id = (int)pps_id;
    const H264Pps *pps = &pps_table[pps_id];
    if (pps->error)
        return pps->error;
    if (!pps->valid || !sps_table[pps->sps_id].valid)
        return H264_ERR_DATA;
    const H264Sps *sps = &sps_table[pps->sps_id];
    if (h->idr && (h->type != H264_SLICE_I || nal_ref_idc == 0))
        return H264_ERR_DATA;

    h->frame_num = (int)h264_u(b, (unsigned)sps->log2_max_frame_num);
    if (!sps->frame_mbs_only) {
        h->field_pic = h264_u(b, 1);
        if (h->field_pic)
            h->bottom = h264_u(b, 1);
    }
    h->structure = !h->field_pic ? H264_FRAME : h->bottom ? H264_BOTTOM : H264_TOP;
    if (h->idr) {
        h->idr_pic_id = h264_ue(b);
        if (h->frame_num != 0)
            return H264_ERR_DATA;
    }
    if (sps->poc_type == 0) {
        h->poc_lsb = (int)h264_u(b, (unsigned)sps->log2_max_poc_lsb);
        if (pps->pic_order_present && !h->field_pic)
            h->delta_poc_bottom = h264_se(b);
    } else if (sps->poc_type == 1 && !sps->delta_pic_order_always_zero) {
        h->delta_poc[0] = h264_se(b);
        if (pps->pic_order_present && !h->field_pic)
            h->delta_poc[1] = h264_se(b);
    }
    if (pps->redundant_pic_cnt_present)
        h->redundant_pic_cnt = (int)h264_ue(b);

    if (h->type == H264_SLICE_B)
        h->direct_spatial = h264_u(b, 1);
    if (h->type != H264_SLICE_I) {
        h->num_ref_idx[0] = pps->num_ref_idx[0];
        h->num_ref_idx[1] = pps->num_ref_idx[1];
        if (h264_u(b, 1)) {                 /* num_ref_idx_active_override_flag */
            uint32_t n = h264_ue(b), m = 0;
            if (h->type == H264_SLICE_B)
                m = h264_ue(b);
            if (n > 31 || m > 31)
                return H264_ERR_DATA;
            h->num_ref_idx[0] = (int)n + 1;
            h->num_ref_idx[1] = (int)m + 1;
        }
        if (h->type != H264_SLICE_B)
            h->num_ref_idx[1] = 0;
        int most = h->field_pic ? 32 : 16;
        if (h->num_ref_idx[0] > most || h->num_ref_idx[1] > most)
            return H264_ERR_DATA;
        for (int l = 0; l < (h->type == H264_SLICE_B ? 2 : 1); l++) {
            int err = parse_ref_mods(b, h, l);
            if (err)
                return err;
        }
        if ((pps->weighted_pred && h->type == H264_SLICE_P)
            || (pps->weighted_bipred == 1 && h->type == H264_SLICE_B)) {
            int err = parse_weights(b, h);
            if (err)
                return err;
        }
    }
    if (nal_ref_idc != 0) {
        int err = parse_marking(b, h);
        if (err)
            return err;
    }
    if (pps->cabac && h->type != H264_SLICE_I) {
        uint32_t idc = h264_ue(b);
        if (idc > 2)
            return H264_ERR_DATA;
        h->cabac_init_idc = (int)idc;
    }
    int32_t qp_delta = h264_se(b);
    if (qp_delta < -pps->init_qp || qp_delta > 51 - pps->init_qp)
        return H264_ERR_DATA;
    h->qp = pps->init_qp + qp_delta;
    if (pps->deblocking_control) {
        uint32_t idc = h264_ue(b);
        if (idc > 2)
            return H264_ERR_DATA;
        h->disable_deblock = (int)idc;
        if (idc != 1) {
            int32_t a = h264_se(b), c = h264_se(b);
            if (a < -6 || a > 6 || c < -6 || c > 6)
                return H264_ERR_DATA;
            h->alpha_offset = a * 2;
            h->beta_offset = c * 2;
        }
    }
    return b->over ? H264_ERR_DATA : 0;
}
