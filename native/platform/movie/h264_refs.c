/* Picture order count, reference lists, reference marking and the order pictures are shown in
   (clauses 8.2.1, 8.2.4, 8.2.5 and C.4). */
#define H264_PRIVATE
#include "h264.h"

#include <stdlib.h>
#include <string.h>

/* ---- picture memory ---- */

int h264_picture_alloc(H264Picture *p, int mb_w, int mb_h)
{
    if (p->memory && p->mb_w == mb_w && p->mb_h == mb_h)
        return 0;
    h264_picture_free(p);
    size_t luma = (size_t)mb_w * 16 * (size_t)mb_h * 16;
    p->memory = calloc(1, luma + luma / 2);
    p->motion = calloc((size_t)mb_w * (size_t)mb_h, sizeof *p->motion);
    if (!p->memory || !p->motion) {
        h264_picture_free(p);
        return H264_ERR_MEMORY;
    }
    p->mb_w = mb_w;
    p->mb_h = mb_h;
    p->plane[0] = p->memory;
    p->plane[1] = p->memory + luma;
    p->plane[2] = p->plane[1] + luma / 4;
    p->stride[0] = mb_w * 16;
    p->stride[1] = p->stride[2] = mb_w * 8;
    return 0;
}

void h264_picture_free(H264Picture *p)
{
    free(p->memory);
    free(p->motion);
    p->memory = NULL;
    p->motion = NULL;
}

static size_t luma_size(const H264Picture *p) { return (size_t)p->mb_w * 16 * (size_t)p->mb_h * 16; }

static void clear_motion(H264Picture *p)
{
    memset(p->motion, 0, (size_t)p->mb_w * (size_t)p->mb_h * sizeof *p->motion);
    for (int i = 0; i < p->mb_w * p->mb_h; i++) {
        memset(p->motion[i].ref, -1, sizeof p->motion[i].ref);
        memset(p->motion[i].pic, -1, sizeof p->motion[i].pic);
    }
}

void h264_picture_grey(H264Picture *p)
{
    memset(p->memory, 128, luma_size(p) * 3 / 2);
    clear_motion(p);
}

/* The samples only: a copy is never what was really moved, so its motion counts as none. */
void h264_picture_copy(H264Picture *to, const H264Picture *from)
{
    memcpy(to->memory, from->memory, luma_size(to) * 3 / 2);
    clear_motion(to);
}

static bool is_reference(const H264Picture *p) { return p->ref_short | p->ref_long; }

static H264Picture *find_free(H264Dec *d)
{
    for (int i = 0; i < H264_POOL; i++) {
        H264Picture *p = &d->pool[i];
        if (!is_reference(p) && !p->waiting && !p->queued && p != d->cur)
            return p;
    }
    return NULL;
}

H264Picture *h264_picture_get(H264Dec *d)
{
    H264Picture *p = find_free(d);
    if (!p && d->queue_len) {               /* nobody takes the finished pictures: the oldest goes */
        d->queue[0]->queued = false;
        memmove(d->queue, d->queue + 1, (size_t)--d->queue_len * sizeof d->queue[0]);
        p = find_free(d);
    }
    if (!p || h264_picture_alloc(p, d->sps.mb_w, d->sps.mb_h))
        return NULL;
    p->fields = 0;
    p->mbaff = p->broken = false;
    p->frame_num = p->frame_num_wrap = p->long_idx = 0;
    p->poc[0] = p->poc[1] = 0;
    return p;
}

/* ---- picture order count ---- */

/* The standard's sums cannot overflow in a valid stream; in a damaged one they just wrap. */
static int32_t add(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }

/* Types 1 and 2 (8.2.1.2, 8.2.1.3), which count from frame_num. Gives the top field's or the frame's count
   before the slice's own deltas. */
static int32_t order_from_frame_num(H264Dec *d, int frame_num, bool idr, bool reference)
{
    const H264Sps *s = &d->sps;
    if (idr)
        d->frame_num_offset = 0;
    else if (d->prev_frame_num > frame_num)
        d->frame_num_offset = add(d->prev_frame_num_offset, 1 << s->log2_max_frame_num);
    else
        d->frame_num_offset = d->prev_frame_num_offset;

    int32_t n = add(d->frame_num_offset, frame_num);
    if (s->poc_type == 2)
        return idr ? 0 : (int32_t)(2u * (uint32_t)n) - !reference;

    int32_t expected = 0;
    if (s->num_ref_frames_in_poc_cycle == 0)
        n = 0;
    if (!reference && n > 0)
        n--;
    if (n > 0) {
        int32_t per_cycle = 0;
        for (int i = 0; i < s->num_ref_frames_in_poc_cycle; i++)
            per_cycle = add(per_cycle, s->offset_for_ref_frame[i]);
        int cycles = (n - 1) / s->num_ref_frames_in_poc_cycle, rest = (n - 1) % s->num_ref_frames_in_poc_cycle;
        expected = (int32_t)((uint32_t)cycles * (uint32_t)per_cycle);
        for (int i = 0; i <= rest; i++)
            expected = add(expected, s->offset_for_ref_frame[i]);
    }
    if (!reference)
        expected = add(expected, s->offset_for_non_ref_pic);
    return expected;
}

void h264_picture_order(H264Dec *d, int32_t poc[2])
{
    const H264SliceHeader *h = &d->sh;
    const H264Sps *s = &d->sps;
    if (s->poc_type == 0) {
        if (h->idr)
            d->prev_poc_msb = d->prev_poc_lsb = 0;
        int32_t max_lsb = 1 << s->log2_max_poc_lsb;
        if (h->poc_lsb < d->prev_poc_lsb && d->prev_poc_lsb - h->poc_lsb >= max_lsb / 2)
            d->poc_msb = add(d->prev_poc_msb, max_lsb);
        else if (h->poc_lsb > d->prev_poc_lsb && h->poc_lsb - d->prev_poc_lsb > max_lsb / 2)
            d->poc_msb = add(d->prev_poc_msb, -max_lsb);
        else
            d->poc_msb = d->prev_poc_msb;
        int32_t v = add(d->poc_msb, h->poc_lsb);
        if (h->structure != H264_BOTTOM)
            poc[0] = v;
        if (h->structure == H264_FRAME)
            poc[1] = add(v, h->delta_poc_bottom);
        else if (h->structure == H264_BOTTOM)
            poc[1] = v;
        return;
    }
    int32_t v = order_from_frame_num(d, h->frame_num, h->idr, h->nal_ref_idc != 0);
    v = add(v, h->delta_poc[0]);            /* zero for type 2 */
    int32_t bottom = s->poc_type == 1 ? add(v, s->offset_for_top_to_bottom) : v;
    if (h->structure != H264_BOTTOM)
        poc[0] = v;
    if (h->structure != H264_TOP)
        poc[1] = add(bottom, h->delta_poc[1]);
}

/* ---- marking ---- */

static void update_frame_num_wrap(H264Dec *d, int frame_num)
{
    for (int i = 0; i < H264_POOL; i++) {
        H264Picture *p = &d->pool[i];
        if (p->ref_short)
            p->frame_num_wrap = p->frame_num > frame_num ? p->frame_num - (1 << d->sps.log2_max_frame_num)
                                                         : p->frame_num;
    }
}

static int count_references(const H264Dec *d)
{
    int n = 0;
    for (int i = 0; i < H264_POOL; i++)
        n += is_reference(&d->pool[i]);
    return n;
}

static H264Picture *oldest_short(H264Dec *d)
{
    H264Picture *oldest = NULL;
    for (int i = 0; i < H264_POOL; i++) {
        H264Picture *p = &d->pool[i];
        if (p->ref_short && p != d->cur && (!oldest || p->frame_num_wrap < oldest->frame_num_wrap))
            oldest = p;
    }
    return oldest;
}

static int max_references(const H264Dec *d) { return d->sps.num_ref_frames ? d->sps.num_ref_frames : 1; }

/* 8.2.5.3: makes room for one more frame by forgetting the oldest short-term ones. */
static void slide_window(H264Dec *d)
{
    while (count_references(d) >= max_references(d)) {
        H264Picture *p = oldest_short(d);
        if (!p)
            return;
        p->ref_short = 0;
    }
}

void h264_drop_references(H264Dec *d)
{
    for (int i = 0; i < H264_POOL; i++)
        d->pool[i].ref_short = d->pool[i].ref_long = 0;
    d->max_long_idx = -1;
}

/* A picture number (8.2.4.1) names a frame or, in field pictures, one field of it. */
static H264Ref split_pic_num(const H264Dec *d, int num, int *frame_part)
{
    H264Ref r = { NULL, H264_FRAME };
    *frame_part = num;
    if (d->structure != H264_FRAME) {
        int odd = num & 1;
        r.structure = odd ? d->structure : 3 - d->structure;
        *frame_part = (num - odd) / 2;
    }
    return r;
}

static H264Ref find_short(H264Dec *d, int pic_num)
{
    int wrap;
    H264Ref r = split_pic_num(d, pic_num, &wrap);
    for (int i = 0; i < H264_POOL; i++) {
        H264Picture *p = &d->pool[i];
        if ((p->ref_short & r.structure) == r.structure && p->frame_num_wrap == wrap)
            r.pic = p;
    }
    return r;
}

static H264Ref find_long(H264Dec *d, int pic_num)
{
    int idx;
    H264Ref r = split_pic_num(d, pic_num, &idx);
    for (int i = 0; i < H264_POOL; i++) {
        H264Picture *p = &d->pool[i];
        if ((p->ref_long & r.structure) == r.structure && p->long_idx == idx)
            r.pic = p;
    }
    return r;
}

/* The frame that has the long-term index loses it, unless it is the frame that gets it now for its
   other field. */
static void free_long_idx(H264Dec *d, int idx, const H264Picture *except)
{
    for (int i = 0; i < H264_POOL; i++) {
        H264Picture *p = &d->pool[i];
        if (p->ref_long && p->long_idx == idx && p != except)
            p->ref_long = 0;
    }
}

static void lost_reference(H264Dec *d)
{
    if (!d->recovering)
        d->has_error = true;
}

static int current_pic_num(const H264Dec *d)
{
    return d->structure == H264_FRAME ? d->sh.frame_num : 2 * d->sh.frame_num + 1;
}

/* 8.2.5.4: the marking commands of the slice header. */
static void adaptive_marking(H264Dec *d, bool *is_long)
{
    const H264SliceHeader *h = &d->first_sh;
    int max_pic_num = (1 << d->sps.log2_max_frame_num) * (d->structure == H264_FRAME ? 1 : 2);
    for (int i = 0; i < h->num_mmco; i++) {
        const H264Mmco *m = &h->mmco[i];
        switch (m->op) {
        case 1:                             /* a short-term picture is no longer needed */
        case 3: {                           /* a short-term picture becomes long-term */
            H264Ref r = { NULL, 0 };
            if (m->arg < (uint32_t)max_pic_num)
                r = find_short(d, current_pic_num(d) - (int)(m->arg + 1));
            if (!r.pic) {
                lost_reference(d);
                break;
            }
            if (m->op == 1) {
                r.pic->ref_short &= (uint8_t)~r.structure;
            } else if (d->max_long_idx < 0 || m->arg2 > (uint32_t)d->max_long_idx) {
                d->has_error = true;
            } else {
                free_long_idx(d, (int)m->arg2, r.pic);
                r.pic->ref_short &= (uint8_t)~r.structure;
                r.pic->ref_long |= (uint8_t)r.structure;
                r.pic->long_idx = (int)m->arg2;
            }
            break;
        }
        case 2: {                           /* a long-term picture is no longer needed */
            H264Ref r = { NULL, 0 };
            if (m->arg < 2 * H264_MAX_REFS)
                r = find_long(d, (int)m->arg);
            if (r.pic)
                r.pic->ref_long &= (uint8_t)~r.structure;
            else
                lost_reference(d);
            break;
        }
        case 4:                             /* how many long-term indices there are */
            if (m->arg > H264_MAX_DPB) {
                d->has_error = true;
                break;
            }
            d->max_long_idx = (int)m->arg - 1;
            for (int k = 0; k < H264_POOL; k++) {
                if (d->pool[k].ref_long && d->pool[k].long_idx > d->max_long_idx)
                    d->pool[k].ref_long = 0;
            }
            break;
        case 5:                             /* everything starts afresh */
            h264_drop_references(d);
            d->mmco5 = true;
            break;
        case 6:                             /* the current picture is long-term */
            if (d->max_long_idx < 0 || m->arg > (uint32_t)d->max_long_idx) {
                d->has_error = true;
                break;
            }
            free_long_idx(d, (int)m->arg, d->cur);
            d->cur->ref_long |= (uint8_t)d->structure;
            d->cur->ref_short &= (uint8_t)~d->structure;
            d->cur->long_idx = (int)m->arg;
            *is_long = true;
            break;
        }
    }
}

void h264_mark_references(H264Dec *d)
{
    const H264SliceHeader *h = &d->first_sh;
    H264Picture *cur = d->cur;
    bool is_long = false;
    d->mmco5 = false;
    update_frame_num_wrap(d, h->frame_num);
    if (h->idr) {
        h264_drop_references(d);
        if (h->long_term_reference) {
            d->max_long_idx = 0;
            cur->ref_long = (uint8_t)d->structure;
            cur->long_idx = 0;
            is_long = true;
        }
    } else if (h->adaptive_marking) {
        adaptive_marking(d, &is_long);
    } else if (!cur->ref_short) {           /* the second field goes with the first */
        slide_window(d);
    }
    if (!is_long) {
        cur->ref_short |= (uint8_t)d->structure;
        cur->frame_num_wrap = cur->frame_num;
    }
    /* Never more than the stream said, whatever its commands did. */
    while (count_references(d) > max_references(d)) {
        H264Picture *p = oldest_short(d);
        for (int i = 0; !p && i < H264_POOL; i++) {
            if (d->pool[i].ref_long && &d->pool[i] != cur)
                p = &d->pool[i];
        }
        if (!p)
            break;
        p->ref_short = p->ref_long = 0;
        d->has_error = true;
    }
}

H264Picture *h264_latest_reference(H264Dec *d)
{
    H264Picture *latest = NULL;
    update_frame_num_wrap(d, d->sh.frame_num);
    for (int i = 0; i < H264_POOL; i++) {
        H264Picture *p = &d->pool[i];
        if (p == d->cur || !is_reference(p) || p->mb_w != d->sps.mb_w || p->mb_h != d->sps.mb_h)
            continue;
        if (!latest || (p->ref_short && (!latest->ref_short || p->frame_num_wrap > latest->frame_num_wrap)))
            latest = p;
    }
    return latest;
}

/* 8.2.5.2: a jump in frame_num. The encoder left frames out on purpose or they were lost; either way they
   take their places among the references. They look like the last picture there was. */
int h264_fill_frame_num_gap(H264Dec *d)
{
    int max = 1 << d->sps.log2_max_frame_num;
    int prev = d->prev_ref_frame_num, frame_num = d->sh.frame_num;
    if (prev < 0 || d->sh.idr || frame_num == prev || frame_num == (prev + 1) % max)
        return 0;
    if (!d->sps.gaps_allowed)
        lost_reference(d);
    H264Picture *like = h264_latest_reference(d);
    int missing = (frame_num - prev - 1 + max) % max, most = max_references(d);
    if (missing > most)                     /* the earlier ones would be pushed out again */
        missing = most;
    for (int n = (frame_num - missing + max) % max; n != frame_num; n = (n + 1) % max) {
        update_frame_num_wrap(d, n);
        slide_window(d);
        H264Picture *p = h264_picture_get(d);
        if (!p)
            return H264_ERR_MEMORY;
        if (like && like != p)
            h264_picture_copy(p, like);
        else if (!like)
            h264_picture_grey(p);
        else
            clear_motion(p);
        like = p;
        p->fields = H264_FRAME;
        p->frame_num = p->frame_num_wrap = n;
        p->ref_short = H264_FRAME;
        p->broken = d->recovering;
        if (d->sps.poc_type != 0) {
            p->poc[0] = p->poc[1] = order_from_frame_num(d, n, false, true);
            if (d->sps.poc_type == 1)
                p->poc[1] = add(p->poc[0], d->sps.offset_for_top_to_bottom);
            d->prev_frame_num_offset = d->frame_num_offset;
        }
        d->prev_frame_num = n;
        d->prev_ref_frame_num = n;
    }
    return 0;
}

/* ---- reference lists ---- */

/* Picture order count of a frame as a whole, or of the only field there is so far. */
static int32_t whole_poc(const H264Picture *p)
{
    H264Ref r = { (H264Picture *)p, p->fields };
    return h264_ref_poc(r);
}

typedef int64_t (*SortKey)(const H264Picture *p);
static int64_t key_newest(const H264Picture *p) { return -(int64_t)p->frame_num_wrap; }
static int64_t key_long(const H264Picture *p) { return p->long_idx; }
static int64_t key_earlier(const H264Picture *p) { return -(int64_t)whole_poc(p); }
static int64_t key_later(const H264Picture *p) { return whole_poc(p); }

static void sort(H264Picture **list, int n, SortKey key)
{
    for (int i = 1; i < n; i++) {
        H264Picture *p = list[i];
        int k = i;
        for (; k > 0 && key(list[k - 1]) > key(p); k--)
            list[k] = list[k - 1];
        list[k] = p;
    }
}

enum { SHORT_ALL, SHORT_EARLIER, SHORT_LATER, LONG };

/* The frames (for a frame) or the frames with at least one reference field (for a field) of one group. */
static int gather(H264Dec *d, int group, int32_t poc, SortKey key, H264Picture **out)
{
    int n = 0;
    for (int i = 0; i < H264_POOL; i++) {
        H264Picture *p = &d->pool[i];
        int marked = group == LONG ? p->ref_long : p->ref_short;
        if (d->structure == H264_FRAME ? marked != H264_FRAME : !marked)
            continue;
        if ((group == SHORT_EARLIER && whole_poc(p) > poc) || (group == SHORT_LATER && whole_poc(p) <= poc))
            continue;
        out[n++] = p;
    }
    sort(out, n, key);
    return n;
}

/* 8.2.4.2.5: for a field, takes fields from the ordered frames, the current parity first and then in
   turn. A frame that lacks the field is passed over; when one parity runs out the other's rest follows. */
static int append(H264Dec *d, H264Ref *list, int n, H264Picture **frames, int count, bool is_long)
{
    if (d->structure == H264_FRAME) {
        for (int i = 0; i < count; i++)
            list[n++] = (H264Ref){ frames[i], H264_FRAME };
        return n;
    }
    int at[2] = { 0, 0 };
    while (at[0] < count || at[1] < count) {
        for (int k = 0; k < 2; k++) {
            int part = k == 0 ? d->structure : 3 - d->structure;
            while (at[k] < count && !((is_long ? frames[at[k]]->ref_long : frames[at[k]]->ref_short) & part))
                at[k]++;
            if (at[k] < count)
                list[n++] = (H264Ref){ frames[at[k]++], part };
        }
    }
    return n;
}

/* 8.2.4.3: moves the pictures the slice header names to the front, one after the other. */
static void modify_list(H264Dec *d, int l)
{
    const H264SliceHeader *h = &d->sh;
    H264Ref *list = d->list[l];
    int max_pic_num = (1 << d->sps.log2_max_frame_num) * (d->structure == H264_FRAME ? 1 : 2);
    int current = current_pic_num(d), predicted = current;
    for (int i = 0; i < h->num_mods[l] && i < h->num_ref_idx[l]; i++) {
        const H264RefMod *m = &h->mods[l][i];
        H264Ref r = { NULL, H264_FRAME };
        if (m->op == 2) {
            if (m->arg < 2 * H264_MAX_REFS)
                r = find_long(d, (int)m->arg);
        } else if (m->arg < (uint32_t)max_pic_num) {
            int diff = (int)m->arg + 1;
            predicted += m->op == 0 ? -diff : diff;
            if (predicted < 0)
                predicted += max_pic_num;
            else if (predicted >= max_pic_num)
                predicted -= max_pic_num;
            r = find_short(d, predicted > current ? predicted - max_pic_num : predicted);
        }
        if (!r.pic) {
            lost_reference(d);
            r = (H264Ref){ &d->missing, d->structure };
        }
        H264Ref moved = r;
        for (int k = i; k < h->num_ref_idx[l]; k++) {
            H264Ref next = list[k];
            list[k] = moved;
            if (next.pic == r.pic && next.structure == r.structure)
                break;                      /* its old place closes up */
            moved = next;
        }
    }
}

void h264_build_ref_lists(H264Dec *d)
{
    const H264SliceHeader *h = &d->sh;
    if (h->type == H264_SLICE_I)
        return;
    update_frame_num_wrap(d, h->frame_num);

    H264Picture *frames[H264_POOL];
    H264Ref init[2][2 * H264_POOL];
    int count[2] = { 0, 0 };
    int n;
    if (h->type == H264_SLICE_P) {
        n = gather(d, SHORT_ALL, 0, key_newest, frames);
        count[0] = append(d, init[0], 0, frames, n, false);
        n = gather(d, LONG, 0, key_long, frames);
        count[0] = append(d, init[0], count[0], frames, n, true);
    } else {
        int32_t poc = h264_ref_poc((H264Ref){ d->cur, d->structure });
        for (int l = 0; l < 2; l++) {
            /* The frames before the current one, the nearest first, then those after; list 1 the other way
               round. For a field the two make one run of frames. */
            n = gather(d, l == 0 ? SHORT_EARLIER : SHORT_LATER, poc, l == 0 ? key_earlier : key_later, frames);
            n += gather(d, l == 0 ? SHORT_LATER : SHORT_EARLIER, poc, l == 0 ? key_later : key_earlier, frames + n);
            count[l] = append(d, init[l], 0, frames, n, false);
            n = gather(d, LONG, 0, key_long, frames);
            count[l] = append(d, init[l], count[l], frames, n, true);
        }
        bool same = count[0] == count[1] && count[1] > 1;
        for (int i = 0; same && i < count[1]; i++)
            same = init[0][i].pic == init[1][i].pic && init[0][i].structure == init[1][i].structure;
        if (same) {
            H264Ref first = init[1][0];
            init[1][0] = init[1][1];
            init[1][1] = first;
        }
    }

    for (int l = 0; l < (h->type == H264_SLICE_B ? 2 : 1); l++) {
        for (int i = 0; i < h->num_ref_idx[l]; i++)
            d->list[l][i] = i < count[l] ? init[l][i] : (H264Ref){ &d->missing, d->structure };
        modify_list(d, l);
        if (d->cur->mbaff) {                /* 8.4.2.1: for a field macroblock each frame is two fields */
            for (int parity = 0; parity < 2; parity++) {
                for (int i = 0; i < h->num_ref_idx[l]; i++) {
                    H264Picture *p = d->list[l][i].pic;
                    d->field_list[parity][l][2 * i] = (H264Ref){ p, parity ? H264_BOTTOM : H264_TOP };
                    d->field_list[parity][l][2 * i + 1] = (H264Ref){ p, parity ? H264_TOP : H264_BOTTOM };
                }
            }
        }
    }

    if (h->type == H264_SLICE_B && d->structure == H264_FRAME) {
        const H264Picture *col = d->list[1][0].pic;
        int64_t poc = h264_ref_poc((H264Ref){ d->cur, H264_FRAME });
        d->col_parity = llabs(col->poc[0] - poc) >= llabs(col->poc[1] - poc);
    }
}

/* ---- output ---- */

static void output_one(H264Dec *d, H264Picture *p)
{
    p->waiting = false;
    if (p->broken && d->recovering)
        return;
    p->queued = true;
    d->queue[d->queue_len++] = p;
}

static H264Picture *first_waiting(H264Dec *d, int *waiting, int *held)
{
    H264Picture *first = NULL;
    *waiting = *held = 0;
    for (int i = 0; i < H264_POOL; i++) {
        H264Picture *p = &d->pool[i];
        *held += p->waiting || is_reference(p);
        if (!p->waiting)
            continue;
        ++*waiting;
        if (!first || whole_poc(p) < whole_poc(first))
            first = p;
    }
    return first;
}

/* C.4.5: a picture is shown once it is sure that none decoded later comes before it: when more wait than
   the stream says it reorders, or when the decoded picture buffer is full. */
void h264_output_picture(H264Dec *d, H264Picture *p)
{
    p->waiting = true;
    for (;;) {
        int waiting, held;
        H264Picture *first = first_waiting(d, &waiting, &held);
        if (!first || !((d->sps.reorder >= 0 && waiting > d->sps.reorder) || held > d->sps.dpb_size))
            return;
        output_one(d, first);
    }
}

void h264_output_all(H264Dec *d)
{
    int waiting, held;
    H264Picture *p;
    while ((p = first_waiting(d, &waiting, &held)) != NULL)
        output_one(d, p);
}

/* ---- time ---- */

int32_t h264_mb_poc(const H264Dec *d)
{
    if (d->cur->mbaff && d->mb_field)
        return d->cur->poc[d->mb_y & 1];
    return h264_ref_poc((H264Ref){ d->cur, d->structure });
}

static int clip_time(int64_t t) { return t < -128 ? -128 : t > 127 ? 127 : (int)t; }

bool h264_time_scale(int32_t cur_poc, H264Ref r0, H264Ref r1, int *scale)
{
    int64_t poc0 = h264_ref_poc(r0), poc1 = h264_ref_poc(r1);
    if (poc0 == poc1 || (r0.pic->ref_long & r0.structure))
        return false;
    int tb = clip_time(cur_poc - poc0), td = clip_time(poc1 - poc0);
    int tx = (16384 + abs(td / 2)) / td;
    *scale = h264_clip((tb * tx + 32) >> 6, -1024, 1023);
    return true;
}
