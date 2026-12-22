/* The decoder itself: from access units to pictures. */
#define H264_PRIVATE
#include "h264.h"

#include <stdlib.h>
#include <string.h>

H264Dec *h264_open(void)
{
    H264Dec *d = calloc(1, sizeof *d);
    if (!d)
        return NULL;
    for (int i = 0; i < H264_POOL; i++)
        d->pool[i].index = i;
    d->missing.index = H264_POOL;
    h264_cavlc_init(d);
    h264_reset(d);
    return d;
}

void h264_close(H264Dec *d)
{
    if (!d)
        return;
    for (int i = 0; i < H264_POOL; i++)
        h264_picture_free(&d->pool[i]);
    h264_picture_free(&d->missing);
    free(d->mb);
    free(d->slices);
    free(d->rbsp);
    free(d);
}

static void release_handed_out(H264Dec *d)
{
    if (d->handed_out)
        d->handed_out->queued = false;
    d->handed_out = NULL;
}

void h264_reset(H264Dec *d)
{
    release_handed_out(d);
    h264_drop_references(d);
    for (int i = 0; i < H264_POOL; i++)
        d->pool[i].waiting = d->pool[i].queued = false;
    d->queue_len = 0;
    d->cur = NULL;
    d->in_picture = false;
    d->synced = d->recovering = false;
    d->recovery_frame_cnt = d->recovery_frame_num = -1;
    d->prev_ref_frame_num = -1;
    d->prev_frame_num = 0;
    d->prev_frame_num_offset = d->frame_num_offset = 0;
    d->prev_poc_msb = d->prev_poc_lsb = d->poc_msb = 0;
}

int h264_next_frame(H264Dec *d, H264Frame *out)
{
    release_handed_out(d);
    if (d->queue_len == 0)
        return 0;
    H264Picture *p = d->queue[0];
    memmove(d->queue, d->queue + 1, (size_t)--d->queue_len * sizeof d->queue[0]);
    d->handed_out = p;
    out->y = p->plane[0] + p->crop_y * p->stride[0] + p->crop_x;
    out->u = p->plane[1] + p->crop_y / 2 * p->stride[1] + p->crop_x / 2;
    out->v = p->plane[2] + p->crop_y / 2 * p->stride[2] + p->crop_x / 2;
    out->stride_y = p->stride[0];
    out->stride_c = p->stride[1];
    out->width = p->width;
    out->height = p->height;
    out->pts = p->pts;
    out->full_range = p->full_range;
    out->matrix = p->matrix;
    return 1;
}

/* ---- pictures ---- */

/* Makes a sequence parameter set the active one. */
static int activate(H264Dec *d, const H264Sps *s)
{
    int count = s->mb_w * s->mb_h;
    d->sps_active = false;
    if (count != d->mb_count) {
        free(d->mb);
        d->mb_count = 0;
        d->mb = calloc((size_t)count, sizeof *d->mb);
        if (!d->mb)
            return H264_ERR_MEMORY;
        d->mb_count = count;
    }
    int err = h264_picture_alloc(&d->missing, s->mb_w, s->mb_h);
    if (err)
        return err;
    h264_picture_grey(&d->missing);
    d->missing.fields = H264_FRAME;
    d->missing.broken = true;
    memcpy(&d->sps, s, sizeof *s);          /* with its padding: start_picture compares the bytes */
    d->sps_active = true;
    return 0;
}

/* A field that never got its other half is shown with its lines doubled. */
static void double_lines(H264Picture *p)
{
    int have = p->fields == H264_BOTTOM;
    for (int c = 0; c < 3; c++) {
        int size = p->stride[c], lines = p->mb_h * (c ? 8 : 16);
        for (int y = 0; y < lines; y += 2)
            memcpy(p->plane[c] + (y + !have) * size, p->plane[c] + (y + have) * size, (size_t)size);
    }
    p->poc[!have] = p->poc[have];
}

/* The frame is complete, or nothing more will come for it. */
static void close_frame(H264Dec *d)
{
    H264Picture *p = d->cur;
    if (!p)
        return;
    d->cur = NULL;
    if (p->fields != H264_FRAME)
        double_lines(p);
    h264_output_picture(d, p);
}

/* Macroblocks no slice brought: they keep what the last reference picture shows there. */
static void conceal(H264Dec *d)
{
    const H264Picture *from = h264_latest_reference(d);
    if (!from)
        from = &d->missing;
    d->has_error = true;
    int w = d->sps.mb_w, field = d->structure != H264_FRAME;
    for (int slot = 0; slot < d->mb_count; slot++) {
        int x = slot % w, row = slot / w;
        if (d->mb[slot].slice >= 0 || (field && (row & 1) != (d->structure == H264_BOTTOM)))
            continue;
        bool lines_apart = field || (d->cur->mbaff && d->mb[(row & ~1) * w + x].field);
        for (int c = 0; c < 3; c++) {
            int size = c ? 8 : 16, stride = d->cur->stride[c];
            for (int y = 0; y < size; y++) {
                int line = lines_apart ? (row >> 1) * 2 * size + (row & 1) + 2 * y : row * size + y;
                size_t at = (size_t)line * (size_t)stride + (size_t)(x * size);
                memcpy(d->cur->plane[c] + at, from->plane[c] + at, (size_t)size);
            }
        }
        H264Motion *m = &d->cur->motion[slot];
        memset(m->mv, 0, sizeof m->mv);
        memset(m->ref, -1, sizeof m->ref);
        memset(m->pic, -1, sizeof m->pic);
        m->field = lines_apart;
    }
}

/* The end of a frame or field: filtering, marking, and what the next picture's order counts on. */
static void finish_picture(H264Dec *d)
{
    if (!d->in_picture)
        return;
    d->in_picture = false;
    const H264SliceHeader *h = &d->first_sh;
    H264Picture *cur = d->cur;
    if (d->mbs_decoded < d->mb_count >> (d->structure != H264_FRAME))
        conceal(d);
    h264_deblock_picture(d);
    cur->fields |= (uint8_t)d->structure;

    if (d->recovery_frame_num == h->frame_num) {        /* from here on nothing old shows any more */
        cur->broken = false;
        d->recovery_frame_num = -1;
    }

    d->mmco5 = false;
    if (h->nal_ref_idc != 0) {
        h264_mark_references(d);
        if (d->mmco5) {
            /* It counts as an IDR from now on: everything before it is shown first and its own order
               starts from zero (8.2.1). */
            h264_output_all(d);
            int32_t base = h264_ref_poc((H264Ref){ cur, d->structure });
            if (d->structure & H264_TOP)
                cur->poc[0] = (int32_t)((uint32_t)cur->poc[0] - (uint32_t)base);
            if (d->structure & H264_BOTTOM)
                cur->poc[1] = (int32_t)((uint32_t)cur->poc[1] - (uint32_t)base);
            cur->frame_num = cur->frame_num_wrap = 0;
            d->prev_poc_msb = 0;
            d->prev_poc_lsb = d->structure == H264_BOTTOM ? 0 : cur->poc[0];
        } else {
            d->prev_poc_msb = d->poc_msb;
            d->prev_poc_lsb = h->poc_lsb;
        }
        d->prev_ref_frame_num = cur->frame_num;
    }
    d->prev_frame_num = cur->frame_num;
    d->prev_frame_num_offset = d->mmco5 ? 0 : d->frame_num_offset;
    if (cur->fields == H264_FRAME)
        close_frame(d);
}

/* 7.4.1.2.4: whether a slice belongs to another picture than the one before it. */
static bool starts_picture(const H264Dec *d, const H264SliceHeader *h)
{
    const H264SliceHeader *p = &d->sh;
    return h->frame_num != p->frame_num || h->pps_id != p->pps_id || h->structure != p->structure
        || (h->nal_ref_idc == 0) != (p->nal_ref_idc == 0) || h->idr != p->idr || h->idr_pic_id != p->idr_pic_id
        || h->poc_lsb != p->poc_lsb || h->delta_poc_bottom != p->delta_poc_bottom
        || h->delta_poc[0] != p->delta_poc[0] || h->delta_poc[1] != p->delta_poc[1];
}

/* Whether the field that starts is the other half of the one before it. */
static bool completes_frame(const H264Dec *d, const H264SliceHeader *h)
{
    const H264Picture *p = d->cur;
    return p && h->field_pic && !h->idr && p->fields == 3 - h->structure && p->frame_num == h->frame_num
        && (d->first_sh.nal_ref_idc != 0) == (h->nal_ref_idc != 0);
}

/* Prepares the picture of the slice header in d->sh. */
static int start_picture(H264Dec *d, int64_t pts)
{
    const H264SliceHeader *h = &d->sh;
    const H264Sps *sps = &d->sps_table[d->pps_table[h->pps_id].sps_id];
    bool second = completes_frame(d, h);
    if (!second)
        close_frame(d);

    if (!d->sps_active || memcmp(&d->sps, sps, sizeof *sps) != 0) {
        /* Only an IDR may change it. */
        if (second || (!h->idr && d->sps_active && d->prev_ref_frame_num >= 0))
            return H264_ERR_DATA;
        h264_output_all(d);
        h264_drop_references(d);
        int err = activate(d, sps);
        if (err)
            return err;
    }
    d->structure = h->structure;
    if (h->idr) {
        h264_output_all(d);                 /* also where the stream allows dropping them */
        h264_drop_references(d);
        d->recovering = false;
        d->recovery_frame_num = -1;
        d->prev_frame_num = 0;
        d->prev_frame_num_offset = 0;
    } else if (!d->synced) {
        d->recovering = true;
        d->recovery_frame_num = (h->frame_num + d->recovery_frame_cnt) % (1 << d->sps.log2_max_frame_num);
        d->prev_frame_num = h->frame_num;
    }
    d->synced = true;

    if (!second) {
        int err = h264_fill_frame_num_gap(d);
        if (err)
            return err;
        H264Picture *p = h264_picture_get(d);
        if (!p)
            return H264_ERR_MEMORY;
        d->cur = p;
        p->mbaff = d->sps.mbaff && !h->field_pic;
        p->frame_num = h->frame_num;
        p->pts = pts;
        p->crop_x = d->sps.crop_left;
        p->crop_y = d->sps.crop_top;
        p->width = d->sps.mb_w * 16 - d->sps.crop_left - d->sps.crop_right;
        p->height = d->sps.mb_h * 16 - d->sps.crop_top - d->sps.crop_bottom;
        p->full_range = d->sps.full_range;
        p->matrix = d->sps.matrix;
        for (int i = 0; i < d->mb_count; i++)
            d->mb[i].slice = -1;
        d->num_slices = 0;
    }
    h264_picture_order(d, d->cur->poc);
    d->first_sh = *h;
    d->mbs_decoded = 0;
    d->in_picture = true;
    return 0;
}

/* ---- units ---- */

static int decode_slice(H264Dec *d, H264Bits *bits, int nal_type, int nal_ref_idc, int64_t pts)
{
    H264SliceHeader h;
    int err = h264_parse_slice_header(bits, nal_type, nal_ref_idc, d->sps_table, d->pps_table, &h);
    if (!d->synced && (err || (!h.idr && d->recovery_frame_cnt < 0)))
        return 0;                           /* nothing to start from yet */
    if (err)
        return err;
    if (h.redundant_pic_cnt > 0)
        return 0;

    bool new_picture = !d->in_picture || starts_picture(d, &h);
    if (new_picture)
        finish_picture(d);
    d->sh = h;
    d->pps = d->pps_table[h.pps_id];
    if (new_picture) {
        err = start_picture(d, pts);
        if (err)
            return err;
    }

    if (d->num_slices == d->max_slices) {
        int n = d->max_slices ? d->max_slices * 2 : 16;
        H264SliceInfo *more = realloc(d->slices, (size_t)n * sizeof *more);
        if (!more)
            return H264_ERR_MEMORY;
        d->slices = more;
        d->max_slices = n;
    }
    d->slice_id = d->num_slices++;
    H264SliceInfo *info = &d->slices[d->slice_id];
    info->disable_deblock = (int8_t)h.disable_deblock;
    info->alpha_offset = (int8_t)h.alpha_offset;
    info->beta_offset = (int8_t)h.beta_offset;
    info->chroma_qp_offset[0] = (int8_t)d->pps.chroma_qp_offset[0];
    info->chroma_qp_offset[1] = (int8_t)d->pps.chroma_qp_offset[1];

    h264_build_ref_lists(d);
    d->bits = *bits;
    return h264_decode_slice_data(d);
}

static int read_sps(H264Dec *d, H264Bits *b)
{
    H264Sps s;
    int id;
    int err = h264_parse_sps(b, &s, &id);
    if (!err)
        memcpy(&d->sps_table[id], &s, sizeof s);
    return err;
}

static int read_pps(H264Dec *d, H264Bits *b)
{
    H264Pps p;
    int id = -1;
    int err = h264_parse_pps(b, &p, &id);
    if (err == H264_ERR_UNSUPPORTED) {
        p.error = err;                      /* it matters only if a picture uses it */
        d->pps_table[id] = p;
        return 0;
    }
    if (!err)
        d->pps_table[id] = p;
    return err;
}

/* Of the messages only the recovery point is of use: how many frames until the picture is right. */
static void read_sei(H264Dec *d, H264Bits *b)
{
    while (h264_more_data(b) && !b->over) {
        uint32_t type = 0, size = 0, v;
        do {
            v = h264_u(b, 8);
            type += v;
        } while (v == 255);
        do {
            v = h264_u(b, 8);
            size += v;
        } while (v == 255);
        if (b->over || size > (b->end - b->pos) / 8)
            return;
        size_t next = b->pos + (size_t)size * 8;
        if (type == 6) {
            uint32_t frames = h264_ue(b);
            if (frames < 65536 && !b->over)
                d->recovery_frame_cnt = (int)frames;
        }
        b->pos = next;
    }
}

/* One NAL unit: takes out the emulation prevention bytes (00 00 03) and finds the stop bit. */
static int decode_nal(H264Dec *d, const uint8_t *nal, size_t size, int64_t pts)
{
    int ref_idc = (nal[0] >> 5) & 3, type = nal[0] & 31;
    if (nal[0] & 0x80)
        return H264_ERR_DATA;
    if (size + H264_PAD > d->rbsp_size) {
        size_t n = size + size / 2 + H264_PAD;
        uint8_t *more = realloc(d->rbsp, n);
        if (!more)
            return H264_ERR_MEMORY;
        d->rbsp = more;
        d->rbsp_size = n;
    }
    size_t len = 0;
    int zeros = 0;
    for (size_t i = 1; i < size; i++) {
        uint8_t v = nal[i];
        if (zeros >= 2 && v == 3) {
            zeros = 0;
            continue;
        }
        zeros = v == 0 ? zeros + 1 : 0;
        d->rbsp[len++] = v;
    }
    memset(d->rbsp + len, 0, H264_PAD);
    while (len > 0 && d->rbsp[len - 1] == 0)
        len--;
    if (len == 0)                           /* an end of sequence or stream, a filler, or damage */
        return type == 1 || (type >= 5 && type <= 8) ? H264_ERR_DATA : 0;
    int stop = 0;
    while (!((d->rbsp[len - 1] >> stop) & 1))
        stop++;
    H264Bits b = { .data = d->rbsp, .pos = 0, .end = len * 8, .stop = len * 8 - 1 - (size_t)stop, .over = false };

    switch (type) {
    case 1:
    case 5:
        return decode_slice(d, &b, type, ref_idc, pts);
    case 2:
    case 3:
    case 4:                                 /* data partitions: the Extended profile */
        return d->synced ? H264_ERR_UNSUPPORTED : 0;
    case 6:
        read_sei(d, &b);
        return 0;
    case 7:
        finish_picture(d);
        return read_sps(d, &b);
    case 8:
        finish_picture(d);
        return read_pps(d, &b);
    default:
        return 0;
    }
}

int h264_decode(H264Dec *d, const uint8_t *unit, size_t size, int64_t pts)
{
    int result = 0;
    release_handed_out(d);
    d->has_error = false;
    d->recovery_frame_cnt = -1;

    /* From start code to start code: 00 00 01. */
    size_t at = 0;
    while (at + 3 <= size && !(unit[at] == 0 && unit[at + 1] == 0 && unit[at + 2] == 1))
        at++;
    if (at + 3 > size)
        return H264_ERR_DATA;
    while (at + 3 < size) {
        size_t start = at + 3, end = start;
        while (end + 3 <= size && !(unit[end] == 0 && unit[end + 1] == 0 && unit[end + 2] == 1))
            end++;
        at = end;
        if (end + 3 > size)
            at = end = size;
        if (end > start) {
            int err = decode_nal(d, unit + start, end - start, pts);
            if (err && !result)
                result = err;
        }
    }
    finish_picture(d);
    if (!result && d->has_error)
        result = H264_ERR_DATA;
    return result;
}

void h264_flush(H264Dec *d)
{
    release_handed_out(d);
    finish_picture(d);
    close_frame(d);
    h264_output_all(d);
}
