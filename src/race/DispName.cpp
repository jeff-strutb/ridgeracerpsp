/* The name display (CDispName, retail 0x0e6854 to 0x0e7114): a player name drawn as a row of
   font glyph sprites standing at a point in the world. Regist turns the name into glyph
   records and builds two sprite lists from them (drawn on alternate frames); Render projects
   the name's two corner points, sizes the row by their screen distance (clamped, and not
   drawn when far too small or large), lays the sprites out from the projected centre and adds
   the display list commands that draw them. The font texture (0x0a000280) is shared by every
   instance: loaded by the setup function, released by the shutdown one. */

void PushTransform();
void PopTransform();

struct Glyph;
struct TextStyle;
struct CInfo;

/* A glyph record as Regist reads it: its place in the font texture and its size. */
struct GlyphRec {
    unsigned short unread0;
    unsigned short u;
    unsigned short v;
    unsigned short width;
    unsigned short height;
};

/* A sprite corner: texture coordinates and position (two per glyph). */
struct Vtx {
    unsigned short u, v;
    float x, y, z;
};

struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

struct Matrix {
    float m[16];
} __attribute__((aligned(16)));

/* The camera as Render reads it: its view rotation and projection. */
struct CameraView {
    char p0[288];
    Matrix view;
    char p352[64];
    Matrix proj;
};

/* The part of the screen object used here (0x017970): an enable flag and the font texture
   file per language. */
struct ScreenInfo {
    int unread0;
    int on;
    char p8[36];
    int font[1];
};

extern "C" {
ScreenInfo *GetSwgOverlay(void);
void ResetStyle(TextStyle *t);
int StringToGlyphs(TextStyle *t, const char *s, GlyphRec *out);
void *EnterTextureFile(int file, int id);
CInfo *FindTextureInfo(int id);
int ReleaseTexture(int id);
unsigned int *WriteTextureSelect(CInfo *info, unsigned int *p);
int Printf(char *buf, int size, const char *fmt, ...);
Matrix *WriteRotationTranspose(const Matrix *m, Matrix *out);
void SetIdentityTransform(void);
void MultiplyTransform(const Matrix *m);
Vec4 *Vec3TransformPoint(Vec4 *d, const Vec4 *a);
Vec4 *Vec3Scale(Vec4 *d, const Vec4 *a, float s);
}

/* Absolute value in double precision. */
static inline double Fabs(double x)
{
    if (!(x >= 0.0))
        x = -x;
    return x;
}

extern char g_logBuffer[];         /* the debug message buffer */

extern int g_nameFontId;            /* the font texture's id */
extern CInfo *g_nameFontTexture;         /* its texture */
extern int g_dispNameReady;            /* set up */

extern float g_nameHeight;          /* the name's height above the point */
extern float g_nameWidthScale;          /* width and height scales */
extern float g_nameHeightScale;
extern float g_nameMinSize;          /* the size clamp */
extern float g_nameMaxSize;
extern float g_nameDrawMin;          /* the drawn size range */
extern float g_nameDrawMax;
extern int g_nameRed;            /* the colour */
extern int g_nameGreen;
extern int g_nameBlue;

class CDispName {
public:
    Vtx *buf[2];
    int nv;
    int n;
    int frame;
    float width;

    CDispName();
    ~CDispName();
    void Regist(const char *name);
    void FreeSprites();
    unsigned int *Render(CameraView *cam, Vec4 *pos, unsigned int *dl);
};

/* @implements 0x0e6854 us LoadNameFont
   WHAT IT DOES: Loads the font texture of the current language (if the screen is enabled) and
   marks the name display set up. */
extern "C" void LoadNameFont(void)
{
    char buf[16];
    GlyphRec g[16];
    int *tab;

    if (GetSwgOverlay()->on == 0)
        return;
    tab = GetSwgOverlay()->font;
    ResetStyle((TextStyle *)buf);
    StringToGlyphs((TextStyle *)buf, "a", g);
    g_nameFontId = 0x0a000280;
    EnterTextureFile(tab[*(unsigned char *)&g[0]], g_nameFontId);
    g_nameFontTexture = FindTextureInfo(g_nameFontId);
    g_dispNameReady = 1;
}

/* @implements 0x0e68f8 us ReleaseNameFont
   WHAT IT DOES: Releases the font texture and marks the name display shut down. Returns the
   release's result. */
extern "C" int ReleaseNameFont(void)
{
    int r = ReleaseTexture(g_nameFontId);
    g_dispNameReady = 0;
    return r;
}

/* @implements 0x0e6920 us WriteNameState
   WHAT IT DOES: Adds the display list commands that select the font texture and the sprite
   drawing state (when set up). Returns the next command slot. */
extern "C" unsigned int *WriteNameState(unsigned int *p)
{
    if (!g_dispNameReady)
        return p;
    p = WriteTextureSelect(g_nameFontTexture, p);
    *p++ = 0x1e000001;
    *p++ = 0x21000001;
    *p++ = 0xdf000032;
    return p;
}

/* @implements 0x0e698c us EndNames
   WHAT IT DOES: Returns its argument. */
extern "C" void *EndNames(void *p)
{
    return p;
}

/* @implements 0x0e6994 us _ZN9CDispNameC2Ev
   WHAT IT DOES: An empty name: no sprite lists. */
/* @implements 0x0e69a0 us _ZN9CDispNameC1Ev
   WHAT IT DOES: The complete-object copy of the constructor. */
CDispName::CDispName()
{
    buf[1] = buf[0] = 0;
}

/* @implements 0x0e69ac us _ZN9CDispNameD2Ev
   WHAT IT DOES: Frees the sprite lists. */
/* @implements 0x0e69c8 us _ZN9CDispNameD1Ev
   WHAT IT DOES: The complete-object copy of the destructor. */
CDispName::~CDispName()
{
    FreeSprites();
}

/* @implements 0x0e69e4 us _ZN9CDispName6RegistEPKc
   WHAT IT DOES: Registers a name: converts it to glyph records (up to 16) and builds both
   sprite lists from them (two corners per glyph, holding its texture rectangle), summing the
   glyph widths into the row width. Nothing when the name is null or the display is not set
   up. */
void CDispName::Regist(const char *name)
{
    char st[16];
    GlyphRec g[16];
    int c;
    int j, i;

    if (name == 0 || !g_dispNameReady)
        return;
    ResetStyle((TextStyle *)st);
    Printf(g_logBuffer, 1024, "CDispName::Regist  Name:%s\n", name);
    c = StringToGlyphs((TextStyle *)st, name, g);
    nv = c * 2;
    n = c;
    buf[0] = new Vtx[nv];
    buf[1] = new Vtx[nv];
    width = 0;
    for (j = 0; j < 2; j++) {
        for (i = 0; i < n; i++) {
            Vtx *v = &buf[j][i * 2];
            v[0].u = g[i].u;
            v[0].v = g[i].v;
            v[1].u = g[i].u + g[i].width;
            v[1].v = g[i].v + g[i].height;
            if (j == 0)
                width += g[i].width;
        }
    }
    frame = 0;
}

/* @implements 0x0e6b1c us _ZN9CDispName11FreeSpritesEv
   WHAT IT DOES: Frees both sprite lists (when the display is set up). */
void CDispName::FreeSprites()
{
    if (!g_dispNameReady)
        return;
    if (buf[0])
        delete[] buf[0];
    if (buf[1])
        delete[] buf[1];
    buf[1] = buf[0] = 0;
}

/* @draft 0x0e6b88 us _ZN9CDispName6RenderEP10CameraViewP4Vec4Pj
   WHAT IT DOES: Draws the name standing above pos (raised by g_nameHeight in place): projects its
   two corners, takes the row's screen size from their distance, clamps it (not drawn below 0.1
   or above 4), lays this frame's sprite list out from the projected centre and adds the
   commands that draw it in the name colour. Returns the next command slot.
   DRAFT: same size; everything past the first call matches. In the prologue retail keeps the
   frame counter in v0 and the corner initialiser's address in v1 (swapped here) and stores
   the initialiser's first word last, in the first call's delay slot; four statement orders
   and declaration splits did not move it. The two double compares of Fabs
   are `!(x >= 0.0)` (retail calls __gedf2 and tests bltz; written `x < 0.0` it called __ltdf2).
   Cycle 2026-11-16: the m.m stores were issued y,z,x against retail's z,x,y (sched2 issues the
   last independent store first); written x,y,z they now match (29 -> 23 words). The 21 left
   are the prologue v0/v1 swap and the late initialiser word above.
   Swap, by allocpri (block-local ranking, rule 74): the initialiser address (8 refs, freq 2000, span 32)
   ranks 3*2000/32*10 = 1875 and takes v0; the frame counter (5 refs, freq 1250, span 18) ranks 1388.
   Retail needs the counter first: its span would have to be 12 or less (or the address below 1388). */
unsigned int *CDispName::Render(CameraView *cam, Vec4 *pos, unsigned int *dl)
{
    if (!g_dispNameReady)
        return dl;
    if (buf[0] == 0) {
        Printf(g_logBuffer, 1024, "CDispName::Render Error.  this instance is not initilized\n");
        return dl;
    }
    pos->y = pos->y + g_nameHeight;
    Vec4 cur;
    Vec4 s;
    Matrix m;
    Vec4 c[2] = { { -1.2f, 0.0f, 0.0f, 1.0f }, { 1.2f, 230.0f, 0.0f, 1.0f } };
    Vec4 a;
    Vec4 b;
    Vtx *v = buf[frame++ & 1];

    WriteRotationTranspose(&cam->view, &m);
    m.m[12] = pos->x;
    m.m[13] = pos->y;
    m.m[14] = pos->z;
    PushTransform();
    SetIdentityTransform();
    MultiplyTransform(&cam->proj);
    MultiplyTransform(&m);
    Vec3TransformPoint(&a, &c[0]);
    Vec3TransformPoint(&b, &c[1]);
    PopTransform();
    if (a.w <= 0.0f)
        return dl;
    Vec3Scale(&a, &a, 1.0f / a.w);
    Vec3Scale(&b, &b, 1.0f / b.w);
    s.x = (a.x + b.x) * 0.5f * 240.0f + 240.0f;
    s.y = (a.y + b.y) * 0.5f * -136.0f + 136.0f;
    s.z = (a.z + b.z) * 0.5f * -32768.0f + 32767.0f;
    float w = Fabs(a.x - b.x) * 2710.027099609375 * g_nameWidthScale;
    float h = Fabs(a.y - b.y) * 272.0f * g_nameHeightScale;
    if (w < g_nameDrawMin)
        return dl;
    if (g_nameDrawMax < w)
        return dl;
    float k = w;
    if (w < g_nameMinSize)
        k = g_nameMinSize;
    if (g_nameMaxSize < w)
        k = g_nameMaxSize;
    k = k / w;
    w = w * k;
    h = h * k;
    cur.x = s.x - width * 0.5f * w;
    cur.y = s.y;
    cur.z = s.z;
    for (int i = 0; i < n; i++) {
        Vtx *q = &v[i * 2];
        q[0].x = cur.x;
        q[0].y = cur.y - h;
        q[0].z = cur.z;
        float d = (float)(q[1].u - q[0].u) * w;
        q[1].x = cur.x + d;
        q[1].y = cur.y;
        q[1].z = cur.z;
        cur.x = cur.x + d;
    }
    *dl++ = 0x23000001;
    *dl++ = 0x1d000000;
    *dl++ = 0x22000000;
    *dl++ = 0x17000000;
    *dl++ = g_nameRed | g_nameGreen << 8 | g_nameBlue << 16 | 0x55000000;
    *dl++ = 0x580000ff;
    *dl++ = 0x12800182;
    *dl++ = ((int)v >> 24 & 0xf) << 16 | 0x10000000;
    *dl++ = ((int)v & 0xffffff) | 0x01000000;
    *dl++ = nv | 0x04060000;
    return dl;
}
