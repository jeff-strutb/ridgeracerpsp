/* The polygon clipping object files (retail 0x029b58 to 0x02bbc0). Course geometry is sent to
   the graphics engine as triangle strips. Strips that cross the clip planes are cut here
   before they are written into the display list: each vertex is tested against four planes
   (the rows of a plane matrix set from the view each frame) and the strips are rebuilt from
   the parts inside. The object files also keep the camera position, a view direction and a
   scale used to push distant vertices along that direction. */

void SaveVfpuMatrices(void *);
void RestoreVfpuMatrices(const void *);

/* A plane: normal and distance. */
struct Plane {
    float x, y, z, w;
};

/* The four clip planes. */
struct PlaneSet {
    Plane p[4];
};

struct Vector4 {
    float x, y, z, w;
};

extern PlaneSet g_clipPlanes;
extern Vector4 g_pushOrigin;
extern Vector4 g_pushDirection;
extern float g_pushScale;

PlaneSet *GetClipPlanes(void);

/* A textured, coloured strip vertex: texture coordinates, colour, position. */
struct TexVertex {
    float u, v;
    unsigned char c[4];
    float x, y, z;
};

/* @draft 0x029b58 us _Z17ClipTexturedStripjP9TexVertexPKS_PjiPS0_PS3_i
   WHAT IT DOES: The vector unit version of the strip clipper, for textured, coloured
   vertices, working in two polygon buffers in the fast on-chip memory at 0x10000. Clips a
   triangle strip against the enabled clip planes (bits 0 to 3 of planes) and writes what is
   left as triangle fans. With strips set, the strip is taken two triangles at a time as a quad (one triangle
   when only one is left); otherwise one triangle at a time, every other one with its vertex
   order reversed to keep the winding. Each polygon is cut against each enabled plane in turn:
   vertices on the inner side are kept, and where an edge crosses the plane a new vertex is
   interpolated along the edge (texture coordinates, colour and position). A polygon with
   something left is written as vertices to out and as base, vertex address and fan commands
   to the display list; the ends of both outputs are returned through outEnd and dlEnd.
   HOW: the distance loop's vector code names the distances it writes, so it is not a volatile one and
   the index is stepped ahead of it; two vertices are the first arm. Both distances and the vertices of
   an edge are read before the first of them is copied. The distances the vector unit reads are volatile:
   only then does the compiler know their slots from the array, and the second load passes the first store.
   Still 56 of 437 words, all registers, in retail's order: retail has the edge loop's remainder in a1 and
   the buffer's address in a2, here a0 and a1. The loop counter (a3, here a2), the edge's vertices (a0 and
   a2, here a2 and a1) and the plane (a2, here a3) follow from those two. Both live in that block only, so
   a third value of the block held a0 beside them, one that left no instruction. References to the vertices
   give the same words; so does the polygon's address in a local; one count shared with the fan, the
   other clippers' order and an inline function for the edge are worse. The two distances as an array of
   two need no volatile, but take 8 bytes more of the frame.
   WAITS: no
   entry: the plane bits, the output, the strip and its vertex count, the display list, the two ends to
   write, whether to take quads; exit: none */
void ClipTexturedStrip(unsigned int planes, TexVertex *out, const TexVertex *in, unsigned int *dl, int n,
              TexVertex **outEnd, unsigned int **dlEnd, int strips)
{
    TexVertex *buf[2];
    int cnt[2];
    float dist[12];
    int k;
    int i;

    buf[0] = (TexVertex *)0x10000;
    buf[1] = (TexVertex *)0x10180;
    for (k = 0; k < n - 2; ) {
        int cur;
        int p;

        cnt[1] = 0;
        cur = 0;
        if (n - k - 2 < 2 || !strips) {
            cnt[0] = 3;
            if (k & 1) {
                buf[0][0] = in[k + 2];
                buf[0][1] = in[k + 1];
                buf[0][2] = in[k];
            } else {
                buf[0][0] = in[k];
                buf[0][1] = in[k + 1];
                buf[0][2] = in[k + 2];
            }
            k++;
        } else {
            cnt[0] = 4;
            buf[0][0] = in[k + 1];
            buf[0][1] = in[k + 3];
            buf[0][2] = in[k + 2];
            buf[0][3] = in[k];
            k += 2;
        }
        for (p = 0; p < 4; p++) {
            if (planes & (1 << p)) {
                Plane *pl = &GetClipPlanes()->p[p];
                int m;

                /* The signed distance of every vertex from the plane, two at a time. */
                for (i = cnt[cur] - 1; i >= 0; ) {
                    if (i >= 2) {
                        __asm__(
                            "lv.q C000.q, 0(%2)\n"
                            "\tlv.s S010.s, %3\n\tlv.s S011.s, %4\n\tlv.s S012.s, %5\n"
                            "\tvone.s S013.s\n"
                            "\tlv.s S020.s, -24+%3\n\tlv.s S021.s, -24+%4\n"
                            "\tvdot.q S100.s, C000.q, C010.q\n"
                            "\tlv.s S022.s, -24+%5\n"
                            "\tvone.s S023.s\n"
                            "\tvdot.q S101.s, C000.q, C020.q\n"
                            "\tsv.s S100.s, %0\n"
                            "\tsv.s S101.s, %1"
                            : "=m"(dist[i]), "=m"(dist[i - 1])
                            : "r"(pl), "m"(buf[cur][i].x), "m"(buf[cur][i].y), "m"(buf[cur][i].z)
                            : "memory");
                        i -= 2;
                    } else {
                        __asm__(
                            "lv.q C000.q, 0(%1)\n"
                            "\tlv.s S010.s, %2\n\tlv.s S011.s, %3\n\tlv.s S012.s, %4\n"
                            "\tvone.s S013.s\n"
                            "\tvdot.q S100.s, C000.q, C010.q\n"
                            "\tsv.s S100.s, %0"
                            : "=m"(dist[i])
                            : "r"(pl), "m"(buf[cur][i].x), "m"(buf[cur][i].y), "m"(buf[cur][i].z)
                            : "memory");
                        i--;
                    }
                }
                m = 0;
                for (i = 0; i < cnt[cur]; i++) {
                    int j = (i + 1) % cnt[cur];
                    TexVertex *kept = &buf[1 - cur][m];
                    const TexVertex *a = &buf[cur][i];
                    float d = dist[i];
                    volatile float di = d;  /* in memory for the vector unit */
                    volatile float dj = dist[j];
                    const TexVertex *b = &buf[cur][j];

                    if (d >= 0.0f) {
                        *kept = *a;
                        m++;
                    }
                    if (d * dj < 0.0f) {
                        /* t = |di| / max(|di| + |dj|, e); the new vertex is a + (b - a) t,
                           the colour converted to floats and back. */
                        __asm__ volatile(
                            "lv.s S200.s, %6\n"
                            "\tlv.s S201.s, %7\n"
                            "\tlbu $8, 8(%8)\n\tlbu $9, 9(%8)\n"
                            "\tvabs.p C200.p, C200.p\n"
                            "\tvcst.s S203.s, VFPU_E\n"
                            "\tlbu $10, 10(%8)\n"
                            "\tvadd.s S202.s, S200.s, S201.s\n"
                            "\tlbu $11, 11(%8)\n"
                            "\tmtv $8, S010.s\n"
                            "\tvmax.s S202.s, S202.s, S203.s\n"
                            "\tmtv $9, S011.s\n\tmtv $10, S012.s\n"
                            "\tvdiv.s S200.s, S200.s, S202.s\n"
                            "\tmtv $11, S013.s\n"
                            "\tlv.s S000.s, 0(%8)\n\tlv.s S001.s, 4(%8)\n"
                            "\tlv.s S020.s, 12(%8)\n\tlv.s S021.s, 16(%8)\n\tlv.s S022.s, 20(%8)\n"
                            "\tvi2f.q C010.q, C010.q, 1/2^0\n"
                            "\tlbu $8, 8(%9)\n\tlbu $9, 9(%9)\n\tlbu $10, 10(%9)\n\tlbu $11, 11(%9)\n"
                            "\tmtv $8, S110.s\n\tmtv $9, S111.s\n\tmtv $10, S112.s\n\tmtv $11, S113.s\n"
                            "\tlv.s S100.s, 0(%9)\n\tlv.s S101.s, 4(%9)\n"
                            "\tlv.s S120.s, 12(%9)\n\tlv.s S121.s, 16(%9)\n\tlv.s S122.s, 20(%9)\n"
                            "\tvi2f.q C110.q, C110.q, 1/2^0\n"
                            "\tvone.s S202.s\n"
                            "\tvsub.s S201.s, S202.s, S200.s\n"
                            "\tvscl.p C300.p, C000.p, S201.s\n"
                            "\tvscl.q C310.q, C010.q, S201.s\n"
                            "\tvscl.t C320.t, C020.t, S201.s\n"
                            "\tvscl.p C000.p, C100.p, S200.s\n"
                            "\tvscl.q C010.q, C110.q, S200.s\n"
                            "\tvscl.t C020.t, C120.t, S200.s\n"
                            "\tvadd.p C000.p, C300.p, C000.p\n"
                            "\tvadd.q C010.q, C310.q, C010.q\n"
                            "\tvadd.t C020.t, C320.t, C020.t\n"
                            "\tsv.s S000.s, %0\n"
                            "\tvf2in.q C010.q, C010.q, 1/2^23\n"
                            "\tsv.s S001.s, %1\n"
                            "\tsv.s S020.s, %3\n"
                            "\tvi2uc.q S120.s, C010.q\n"
                            "\tsv.s S021.s, %4\n"
                            "\tsv.s S022.s, %5\n"
                            "\tsv.s S120.s, %2"
                            : : "m"(buf[1 - cur][m].u), "m"(buf[1 - cur][m].v), "m"(buf[1 - cur][m].c[0]),
                              "m"(buf[1 - cur][m].x), "m"(buf[1 - cur][m].y), "m"(buf[1 - cur][m].z),
                              "m"(di), "m"(dj), "r"(a), "r"(b)
                            : "$8", "$9", "$10", "$11");
                        m++;
                    }
                }
                if (m == 0)
                    goto next;
                cnt[1 - cur] = m;
                cur = 1 - cur;
                cnt[1 - cur] = 0;
            }
        }
        {
            *dl++ = ((((int)out >> 24) & 0xf) << 16) | 0x10000000;
            *dl++ = ((unsigned int)out & 0xffffff) | 0x01000000;
            int c = cnt[cur];
            *dl++ = c | 0x04050000;
            for (i = 0; i < c; i++)
                *out++ = buf[cur][i];
        }
    next:;
    }
    *outEnd = out;
    *dlEnd = dl;
}

static inline float Abs(float x)
{
    return x < 0.0f ? -x : x;
}

/* A coloured, lit strip vertex: colour, three normal shorts, position. */
struct LitVertex {
    unsigned char r, g, b, a;
    unsigned short nx, ny, nz;
    float x, y, z;
};

/* A textured, coloured, lit strip vertex. */
struct TexLitVertex {
    float u, v;
    unsigned char r, g, b, a;
    unsigned short nx, ny, nz;
    float x, y, z;
};

/* A textured, lit strip vertex. */
struct TexNormVertex {
    float u, v;
    unsigned short nx, ny, nz;
    float x, y, z;
};

/* @implements 0x02a22c us _Z12ClipLitStripjP9LitVertexPKS_PjiPS0_PS3_
   WHAT IT DOES: Clips a triangle strip of coloured, lit vertices against the enabled clip planes (bits 0 to 3 of
   planes) and writes what is left as triangle fans. The strip is taken two triangles at a time
   as a quad (one triangle when only one is left). Each polygon is cut against each enabled
   plane in turn: vertices on the inner side are kept, and where an edge crosses the plane a
   new vertex is interpolated along the edge (position and colour; the normal is taken from the edge's
   first vertex). A polygon with something left is written as vertices to out and as base,
   vertex address and fan commands to the display list; the ends of both outputs are returned
   through outEnd and dlEnd.
   HOW: a new vertex is written through the full index each time: the conversions of the colour to
   unsigned branch, and retail forms the address again after each.
   One counter serves all the loops of a polygon. The one triangle comes first; each arm names its
   vertex count ahead of the copies (the quad's is stored after the second vertex). One count serves
   the edge loop's divisor and the fan.
   entry: the plane bits, the output, the strip, the display list, the strip's vertex count, the two ends
   to write; exit: none */
void ClipLitStrip(unsigned int planes, LitVertex *out, const LitVertex *in, unsigned int *dl, int n,
              LitVertex **outEnd, unsigned int **dlEnd)
{
    LitVertex buf[2][10];
    int cnt[2];
    float dist[12];
    int k;
    int i;

    for (k = 0; k < n - 2; ) {
        int cur;
        int c;
        int p;

        cnt[1] = 0;
        cur = 0;
        if (n - k - 2 < 2) {
            int num = 3;

            cnt[0] = num;
            buf[0][0] = in[k];
            buf[0][1] = in[k + 1];
            buf[0][2] = in[k + 2];
            k++;
        } else {
            int num = 4;

            buf[0][0] = in[k + 1];
            buf[0][1] = in[k + 3];
            cnt[0] = num;
            buf[0][2] = in[k + 2];
            buf[0][3] = in[k];
            k += 2;
        }
        for (p = 0; p < 4; p++) {
            if (planes & (1 << p)) {
                Plane *pl = &GetClipPlanes()->p[p];
                int m;

                for (i = 0; i < cnt[cur]; i++)
                    dist[i] = buf[cur][i].x * pl->x + buf[cur][i].y * pl->y
                              + buf[cur][i].z * pl->z + pl->w;
                m = 0;
                for (i = 0; i < cnt[cur]; i++) {
                    LitVertex *a = &buf[cur][i];
                    int j;

                    c = cnt[cur];
                    j = (i + 1) % c;
                    float di = dist[i];
                    LitVertex *b = &buf[cur][j];
                    float dj = dist[j];

                    if (di >= 0.0f) {
                        buf[1 - cur][m] = *a;
                        m++;
                    }
                    if (di * dj < 0.0f) {
                        float ai = Abs(di);
                        float s = ai + Abs(dj);
                        float t = 0.0f;

                        if (s != 0.0f)
                            t = ai / s;
                        buf[1 - cur][m].x = a->x * (1.0f - t) + t * b->x;
                        buf[1 - cur][m].y = a->y * (1.0f - t) + t * b->y;
                        buf[1 - cur][m].z = a->z * (1.0f - t) + t * b->z;
                        buf[1 - cur][m].nx = a->nx;
                        buf[1 - cur][m].ny = a->ny;
                        buf[1 - cur][m].nz = a->nz;
                        buf[1 - cur][m].r = (unsigned char)(a->r * (1.0f - t) + t * b->r);
                        buf[1 - cur][m].g = (unsigned char)(a->g * (1.0f - t) + t * b->g);
                        buf[1 - cur][m].b = (unsigned char)(a->b * (1.0f - t) + t * b->b);
                        buf[1 - cur][m].a = (unsigned char)(a->a * (1.0f - t) + t * b->a);
                        m++;
                    }
                }
                if (m == 0)
                    goto next;
                cnt[1 - cur] = m;
                cur = 1 - cur;
                cnt[1 - cur] = 0;
            }
        }
        {
            *dl++ = ((((int)out >> 24) & 0xf) << 16) | 0x10000000;
            *dl++ = ((unsigned int)out & 0xffffff) | 0x01000000;
            c = cnt[cur];
            *dl++ = c | 0x04050000;
            for (i = 0; i < c; i++)
                *out++ = buf[cur][i];
        }
    next:;
    }
    *outEnd = out;
    *dlEnd = dl;
}

/* @draft 0x02a910 us _Z20ClipTexturedLitStripjP12TexLitVertexPKS_PjiPS0_PS3_
   WHAT IT DOES: Clips a triangle strip of textured, coloured, lit vertices against the enabled clip planes (bits 0 to 3 of
   planes) and writes what is left as triangle fans. The strip is taken two triangles at a time
   as a quad (one triangle when only one is left). Each polygon is cut against each enabled
   plane in turn: vertices on the inner side are kept, and where an edge crosses the plane a
   new vertex is interpolated along the edge (position, colour and texture coordinates; the normal is taken from the edge's
   first vertex). A polygon with something left is written as vertices to out and as base,
   vertex address and fan commands to the display list; the ends of both outputs are returned
   through outEnd and dlEnd.
   HOW: a new vertex is written through the full index each time: the conversions of the colour to
   unsigned branch, and retail forms the address again after each.
   One counter serves all the loops of a polygon. The one triangle comes first; each arm names its
   vertex count ahead of the copies (the quad's is stored after the second vertex). One count serves
   the edge loop's divisor and the fan.
   Open (6 of 483 words): the trap of the division comes after the address of the edge's first
   vertex, in retail before it. Reading the distance after the division puts it there (a load waits for
   a trap ahead of it) but swaps v0 and v1: with four uses each, the distance's address then lives four
   steps and the vertex's three; retail has the distance's first, so one more step stood in the vertex's.
   The count local to the edge, or j stepped and then reduced, does not add it.
   WAITS: no
   entry: the plane bits, the output, the strip, the display list, the strip's vertex count, the two ends
   to write; exit: none */
void ClipTexturedLitStrip(unsigned int planes, TexLitVertex *out, const TexLitVertex *in, unsigned int *dl,
              int n, TexLitVertex **outEnd, unsigned int **dlEnd)
{
    TexLitVertex buf[2][10];
    int cnt[2];
    float dist[12];
    int k;
    int i;

    for (k = 0; k < n - 2; ) {
        int cur;
        int c;
        int p;

        cnt[1] = 0;
        cur = 0;
        if (n - k - 2 < 2) {
            int num = 3;

            cnt[0] = num;
            buf[0][0] = in[k];
            buf[0][1] = in[k + 1];
            buf[0][2] = in[k + 2];
            k++;
        } else {
            int num = 4;

            buf[0][0] = in[k + 1];
            buf[0][1] = in[k + 3];
            cnt[0] = num;
            buf[0][2] = in[k + 2];
            buf[0][3] = in[k];
            k += 2;
        }
        for (p = 0; p < 4; p++) {
            if (planes & (1 << p)) {
                Plane *pl = &GetClipPlanes()->p[p];
                int m;

                for (i = 0; i < cnt[cur]; i++)
                    dist[i] = buf[cur][i].x * pl->x + buf[cur][i].y * pl->y
                              + buf[cur][i].z * pl->z + pl->w;
                m = 0;
                for (i = 0; i < cnt[cur]; i++) {
                    TexLitVertex *a = &buf[cur][i];
                    float di = dist[i];
                    int j;

                    c = cnt[cur];
                    j = (i + 1) % c;
                    TexLitVertex *b = &buf[cur][j];
                    float dj = dist[j];

                    if (di >= 0.0f) {
                        buf[1 - cur][m] = *a;
                        m++;
                    }
                    if (di * dj < 0.0f) {
                        float ai = Abs(di);
                        float s = ai + Abs(dj);
                        float t = 0.0f;

                        if (s != 0.0f)
                            t = ai / s;
                        buf[1 - cur][m].x = a->x * (1.0f - t) + t * b->x;
                        buf[1 - cur][m].y = a->y * (1.0f - t) + t * b->y;
                        buf[1 - cur][m].z = a->z * (1.0f - t) + t * b->z;
                        buf[1 - cur][m].nx = a->nx;
                        buf[1 - cur][m].ny = a->ny;
                        buf[1 - cur][m].nz = a->nz;
                        buf[1 - cur][m].r = (unsigned char)(a->r * (1.0f - t) + t * b->r);
                        buf[1 - cur][m].g = (unsigned char)(a->g * (1.0f - t) + t * b->g);
                        buf[1 - cur][m].b = (unsigned char)(a->b * (1.0f - t) + t * b->b);
                        buf[1 - cur][m].a = (unsigned char)(a->a * (1.0f - t) + t * b->a);
                        buf[1 - cur][m].u = a->u * (1.0f - t) + t * b->u;
                        buf[1 - cur][m].v = a->v * (1.0f - t) + t * b->v;
                        m++;
                    }
                }
                if (m == 0)
                    goto next;
                cnt[1 - cur] = m;
                cur = 1 - cur;
                cnt[1 - cur] = 0;
            }
        }
        {
            *dl++ = ((((int)out >> 24) & 0xf) << 16) | 0x10000000;
            *dl++ = ((unsigned int)out & 0xffffff) | 0x01000000;
            c = cnt[cur];
            *dl++ = c | 0x04050000;
            for (i = 0; i < c; i++)
                *out++ = buf[cur][i];
        }
    next:;
    }
    *outEnd = out;
    *dlEnd = dl;
}

/* @implements 0x02b09c us _Z23ClipTexturedNormalStripjP13TexNormVertexPKS_PjiPS0_PS3_
   WHAT IT DOES: Clips a triangle strip of textured, lit vertices against the enabled clip planes (bits 0 to 3 of
   planes) and writes what is left as triangle fans. The strip is taken two triangles at a time
   as a quad (one triangle when only one is left). Each polygon is cut against each enabled
   plane in turn: vertices on the inner side are kept, and where an edge crosses the plane a
   new vertex is interpolated along the edge (position and texture coordinates; the normal is taken from the edge's
   first vertex). A polygon with something left is written as vertices to out and as base,
   vertex address and fan commands to the display list; the ends of both outputs are returned
   through outEnd and dlEnd.
   HOW: a new vertex is written through the full index each time: the conversions of the colour to
   unsigned branch, and retail forms the address again after each.
   One counter serves all the loops of a polygon. The one triangle comes first; each arm names its
   vertex count ahead of the copies (the quad's is stored after the second vertex). One count serves
   the edge loop's divisor and the fan.
   entry: the plane bits, the output, the strip, the display list, the strip's vertex count, the two ends
   to write; exit: none */
void ClipTexturedNormalStrip(unsigned int planes, TexNormVertex *out, const TexNormVertex *in,
              unsigned int *dl, int n, TexNormVertex **outEnd, unsigned int **dlEnd)
{
    TexNormVertex buf[2][10];
    int cnt[2];
    float dist[12];
    int k;
    int i;

    for (k = 0; k < n - 2; ) {
        int cur;
        int c;
        int p;

        cnt[1] = 0;
        cur = 0;
        if (n - k - 2 < 2) {
            int num = 3;

            cnt[0] = num;
            buf[0][0] = in[k];
            buf[0][1] = in[k + 1];
            buf[0][2] = in[k + 2];
            k++;
        } else {
            int num = 4;

            buf[0][0] = in[k + 1];
            buf[0][1] = in[k + 3];
            cnt[0] = num;
            buf[0][2] = in[k + 2];
            buf[0][3] = in[k];
            k += 2;
        }
        for (p = 0; p < 4; p++) {
            if (planes & (1 << p)) {
                Plane *pl = &GetClipPlanes()->p[p];
                int m;

                for (i = 0; i < cnt[cur]; i++)
                    dist[i] = buf[cur][i].x * pl->x + buf[cur][i].y * pl->y
                              + buf[cur][i].z * pl->z + pl->w;
                m = 0;
                for (i = 0; i < cnt[cur]; i++) {
                    TexNormVertex *a = &buf[cur][i];
                    int j;

                    c = cnt[cur];
                    j = (i + 1) % c;
                    float di = dist[i];
                    TexNormVertex *b = &buf[cur][j];
                    float dj = dist[j];

                    if (di >= 0.0f) {
                        buf[1 - cur][m] = *a;
                        m++;
                    }
                    if (di * dj < 0.0f) {
                        float ai = Abs(di);
                        float s = ai + Abs(dj);
                        float t = 0.0f;

                        if (s != 0.0f)
                            t = ai / s;
                        buf[1 - cur][m].x = a->x * (1.0f - t) + t * b->x;
                        buf[1 - cur][m].y = a->y * (1.0f - t) + t * b->y;
                        buf[1 - cur][m].z = a->z * (1.0f - t) + t * b->z;
                        buf[1 - cur][m].nx = a->nx;
                        buf[1 - cur][m].ny = a->ny;
                        buf[1 - cur][m].nz = a->nz;
                        buf[1 - cur][m].u = a->u * (1.0f - t) + t * b->u;
                        buf[1 - cur][m].v = a->v * (1.0f - t) + t * b->v;
                        m++;
                    }
                }
                if (m == 0)
                    goto next;
                cnt[1 - cur] = m;
                cur = 1 - cur;
                cnt[1 - cur] = 0;
            }
        }
        {
            *dl++ = ((((int)out >> 24) & 0xf) << 16) | 0x10000000;
            *dl++ = ((unsigned int)out & 0xffffff) | 0x01000000;
            c = cnt[cur];
            *dl++ = c | 0x04050000;
            for (i = 0; i < c; i++)
                *out++ = buf[cur][i];
        }
    next:;
    }
    *outEnd = out;
    *dlEnd = dl;
}

/* @implements 0x02b67c us _Z13SetClipPlanesPK8PlaneSet
   WHAT IT DOES: Sets the four clip planes from the given plane matrix. */
void SetClipPlanes(const PlaneSet *m)
{
    g_clipPlanes.p[0] = m->p[0];
    g_clipPlanes.p[1] = m->p[1];
    g_clipPlanes.p[2] = m->p[2];
    g_clipPlanes.p[3] = m->p[3];
}

/* @implements 0x02b714 us _Z16OffsetClipPlanesPK8PlaneSetf
   WHAT IT DOES: Sets the four clip planes from the given plane matrix, then moves each plane
   by the given distance along its own second axis (the fourth component becomes minus the
   second times the distance). */
void OffsetClipPlanes(const PlaneSet *m, float d)
{
    g_clipPlanes.p[0] = m->p[0];
    g_clipPlanes.p[1] = m->p[1];
    g_clipPlanes.p[2] = m->p[2];
    g_clipPlanes.p[3] = m->p[3];
    g_clipPlanes.p[0].w = -g_clipPlanes.p[0].y * d;
    g_clipPlanes.p[1].w = -g_clipPlanes.p[1].y * d;
    g_clipPlanes.p[2].w = -g_clipPlanes.p[2].y * d;
    g_clipPlanes.p[3].w = -g_clipPlanes.p[3].y * d;
}

/* @implements 0x02b7e4 us _Z13GetClipPlanesv
   WHAT IT DOES: Returns the four clip planes. */
PlaneSet *GetClipPlanes(void)
{
    return &g_clipPlanes;
}

/* @implements 0x02b7f0 us _Z13SetPushOriginPK7Vector4
   WHAT IT DOES: Sets the camera position. */
void SetPushOrigin(const Vector4 *v)
{
    g_pushOrigin = *v;
}

/* @implements 0x02b81c us _Z16SetPushDirectionPK7Vector4
   WHAT IT DOES: Sets the direction distant vertices are pushed along. */
void SetPushDirection(const Vector4 *v)
{
    g_pushDirection = *v;
}

/* @implements 0x02b848 us _Z12SetPushScalef
   WHAT IT DOES: Sets how far distant vertices are pushed per unit of distance. */
void SetPushScale(float s)
{
    g_pushScale = s;
}

extern "C" Vector4 *Vec3Scale(Vector4 *out, const Vector4 *in, float t);

/* A strip vertex: texture coordinates and colour, then the position. */
struct StripVertex {
    int uvColour[3];
    float pos[3];
};

/* @draft 0x02b854 us _Z20PushStripsFromCameraiP11StripVertexPjPKjPS0_PS1_
   WHAT IT DOES: Copies a display list of triangle strips into a new list and a new vertex
   buffer, pushing every vertex away from the camera along the push direction by its distance
   from the camera times the push scale. The camera position used is first adjusted for the
   given mode. The source list is a header of four words, then per strip its vertex address
   (base and offset commands) and its primitive command, up to a return command. For each strip
   the new list gets base, vertex address and triangle strip commands pointing at the moved
   vertices. The ends of both outputs are returned through the last two arguments. The VFPU
   matrices the routine uses are saved and restored around it.
   HOW: the three commands are read first; the count and the source address are taken out of them after
   the new base and address commands are written.
   Still 3 of 219 words, the order of three steps in the last arm: retail steps the count, out and the
   source, here out, the source and the count. Only the loop test, in a later block, uses the count's
   step, which gives it priority 0 against 1. The other two arms end in a jump, which holds their order;
   so did retail's last arm. A test of the count in each arm (continue, or goto the top) gives the order
   but changes how often the outer loop is taken to run, and its four constants change registers; so
   does a test in the last arm alone (the outer loop's frequency goes from 122 to 55). Neither a type nor
   a value set earlier can raise the count's step, as only its place before a jump ranks it.
   WAITS: no
   entry: the mode, the new vertices, the new list, the source list, the two ends to write; exit: none */
void PushStripsFromCamera(int mode, StripVertex *out, unsigned int *dl, const unsigned int *cmds,
              StripVertex **outEnd, unsigned int **dlEnd)
{
    char save[192];
    Vector4 cam;
    unsigned int c;

    SaveVfpuMatrices(save);
    *dl++ = *cmds++;
    *dl++ = *cmds++;
    *dl++ = *cmds++;
    *dl++ = *cmds++;
    Vec3Scale(&cam, &g_pushOrigin, (float)(1 - mode));
    __asm__ volatile(
        "lv.q C730.q, %0\n"
        "\tlv.s S720.s, %1\n"
        "\tlv.q C710.q, %2"
        : : "m"(cam), "m"(g_pushScale), "m"(g_pushDirection));
    do {
        c = *cmds++;
        unsigned int lo = *cmds++;
        unsigned int prim = *cmds++;

        int n = prim & 0xff;
        StripVertex *src = (StripVertex *)(((c & 0xff0000) << 8) | (lo & 0xffffff));

        *dl++ = ((((int)out >> 24) & 0xf) << 16) | 0x10000000;
        *dl++ = ((unsigned int)out & 0xffffff) | 0x01000000;
        *dl++ = n | 0x04040000;
        int left = n;
        do {
            if (left > 3) {
                __asm__ volatile(
                    "lv.s S000.s, 12(%0)\n\tlv.s S001.s, 16(%0)\n\tlv.s S002.s, 20(%0)\n"
                    "\tlv.s S200.s, 36(%0)\n\tlv.s S201.s, 40(%0)\n\tlv.s S202.s, 44(%0)\n"
                    "\tlv.s S400.s, 60(%0)\n\tlv.s S401.s, 64(%0)\n\tlv.s S402.s, 68(%0)\n"
                    "\tvsub.t C010.t, C000.t, C730.t\n"
                    "\tvsub.t C210.t, C200.t, C730.t\n"
                    "\tvsub.t C410.t, C400.t, C730.t\n"
                    "\tlw $8, 0(%0)\n\tlw $9, 4(%0)\n"
                    "\tvdot.t S020.s, C010.t, C010.t\n"
                    "\tlw $10, 8(%0)\n"
                    "\tvdot.t S220.s, C210.t, C210.t\n"
                    "\tvdot.t S420.s, C410.t, C410.t\n"
                    "\tsw $8, 0(%1)\n\tsw $9, 4(%1)\n"
                    "\tvsqrt.s S020.s, S020.s\n"
                    "\tsw $10, 8(%1)\n"
                    "\tvsqrt.s S220.s, S220.s\n"
                    "\tvsqrt.s S420.s, S420.s\n"
                    "\tlw $8, 24(%0)\n\tlw $9, 28(%0)\n\tlw $10, 32(%0)\n"
                    "\tvmul.s S020.s, S020.s, S720.s\n"
                    "\tvmul.s S220.s, S220.s, S720.s\n"
                    "\tvmul.s S420.s, S420.s, S720.s\n"
                    "\tsw $8, 24(%1)\n\tsw $9, 28(%1)\n\tsw $10, 32(%1)\n"
                    "\tvscl.t C100.t, C710.t, S020.s\n"
                    "\tvscl.t C300.t, C710.t, S220.s\n"
                    "\tvscl.t C500.t, C710.t, S420.s\n"
                    "\tlw $8, 48(%0)\n\tlw $9, 52(%0)\n\tlw $10, 56(%0)\n"
                    "\tvadd.t C100.t, C000.t, C100.t\n"
                    "\tvadd.t C300.t, C200.t, C300.t\n"
                    "\tvadd.t C500.t, C400.t, C500.t\n"
                    "\tsw $8, 48(%1)\n\tsw $9, 52(%1)\n\tsw $10, 56(%1)\n"
                    "\tsv.s S100.s, 12(%1)\n\tsv.s S101.s, 16(%1)\n\tsv.s S102.s, 20(%1)\n"
                    "\tsv.s S300.s, 36(%1)\n\tsv.s S301.s, 40(%1)\n\tsv.s S302.s, 44(%1)\n"
                    "\tsv.s S500.s, 60(%1)\n\tsv.s S501.s, 64(%1)\n\tsv.s S502.s, 68(%1)"
                    : : "r"(src), "r"(out) : "$8", "$9", "$10", "memory");
                left -= 3;
                out += 3;
                src += 3;
            } else if (left > 2) {
                __asm__ volatile(
                    "lv.s S000.s, 12(%0)\n\tlv.s S001.s, 16(%0)\n\tlv.s S002.s, 20(%0)\n"
                    "\tlv.s S200.s, 36(%0)\n\tlv.s S201.s, 40(%0)\n\tlv.s S202.s, 44(%0)\n"
                    "\tvsub.t C010.t, C000.t, C730.t\n"
                    "\tvsub.t C210.t, C200.t, C730.t\n"
                    "\tlw $8, 0(%0)\n\tlw $9, 4(%0)\n\tlw $10, 8(%0)\n"
                    "\tvdot.t S020.s, C010.t, C010.t\n"
                    "\tvdot.t S220.s, C210.t, C210.t\n"
                    "\tsw $8, 0(%1)\n\tsw $9, 4(%1)\n\tsw $10, 8(%1)\n"
                    "\tvsqrt.s S020.s, S020.s\n"
                    "\tvsqrt.s S220.s, S220.s\n"
                    "\tlw $8, 24(%0)\n\tlw $9, 28(%0)\n\tlw $10, 32(%0)\n"
                    "\tvmul.s S020.s, S020.s, S720.s\n"
                    "\tvmul.s S220.s, S220.s, S720.s\n"
                    "\tsw $8, 24(%1)\n\tsw $9, 28(%1)\n\tsw $10, 32(%1)\n"
                    "\tvscl.t C100.t, C710.t, S020.s\n"
                    "\tvscl.t C300.t, C710.t, S220.s\n"
                    "\tvadd.t C100.t, C000.t, C100.t\n"
                    "\tvadd.t C300.t, C200.t, C300.t\n"
                    "\tsv.s S100.s, 12(%1)\n\tsv.s S101.s, 16(%1)\n\tsv.s S102.s, 20(%1)\n"
                    "\tsv.s S300.s, 36(%1)\n\tsv.s S301.s, 40(%1)\n\tsv.s S302.s, 44(%1)"
                    : : "r"(src), "r"(out) : "$8", "$9", "$10", "memory");
                left -= 2;
                out += 2;
                src += 2;
            } else {
                __asm__ volatile(
                    "lv.s S000.s, 12(%0)\n\tlv.s S001.s, 16(%0)\n\tlv.s S002.s, 20(%0)\n"
                    "\tvsub.t C010.t, C000.t, C730.t\n"
                    "\tlw $8, 0(%0)\n\tlw $9, 4(%0)\n\tlw $10, 8(%0)\n"
                    "\tvdot.t S020.s, C010.t, C010.t\n"
                    "\tvsqrt.s S020.s, S020.s\n"
                    "\tsw $8, 0(%1)\n\tsw $9, 4(%1)\n\tsw $10, 8(%1)\n"
                    "\tvmul.s S020.s, S020.s, S720.s\n"
                    "\tvscl.t C100.t, C710.t, S020.s\n"
                    "\tvadd.t C100.t, C000.t, C100.t\n"
                    "\tsv.s S100.s, 12(%1)\n\tsv.s S101.s, 16(%1)\n\tsv.s S102.s, 20(%1)"
                    : : "r"(src), "r"(out) : "$8", "$9", "$10", "memory");
                left--;
                out++;
                src++;
            }
        } while (left != 0);
    } while ((*cmds >> 24) != 11);
    *outEnd = out;
    *dlEnd = dl;
    RestoreVfpuMatrices(save);
}
