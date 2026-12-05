/* The movie controller's drawing half (retail 0x160a88 to 0x161df8): swg::MovieController runs
   the draw commands of the clip's current frame. The frame's command stream is walked through a
   table of member-function pointers (one per opcode); each command that places something is
   dispatched by its kind through a second table, composes the clip's world matrix and colour
   transform with the placed object's and draws what it holds through further tables. The class
   is the one declared in SwgMovieController.cpp (same object layout), repeated here because
   each source declares what it uses. */

extern "C" {
void _ZdlPv(void *);
void *memset(void *, int, unsigned int);
void f_161e48(void *, int, void *);
int f_15c07c(void *, int, int);
char *f_15c098(void *, int, int);
void f_15bbac(void *, const void *);
void f_16091c(void *, unsigned int);
void f_15bee8(void *, int);
void f_15c2a4(void *, const void *, const void *, int);
}

namespace swg {

struct Matrix {
    float a, b, m2, depth, c, d, m6, m7, m8, m9, m10, m11, tx, ty, m14, m15;
    Matrix Inverse() const
    {
        float det = a * d - c * b;
        Matrix r;
        if (det == 0.0f) {
            r = *this;
        } else {
            memset(&r, 0, sizeof(r));
            r.a = d / det;
            r.b = -b / det;
            r.c = -c / det;
            r.d = a / det;
            r.m10 = 1.0f;
            r.tx = (c * ty - tx * d) / det;
            r.ty = (tx * b - a * ty) / det;
            r.m15 = 1.0f;
        }
        return r;
    }
    void Apply(float *x, float *y) const
    {
        float px = *x;
        float py = *y;
        *x = a * px + c * py + tx;
        *y = b * px + d * py + ty;
    }
};
static inline void Mul(Matrix &dst, const Matrix &p, const Matrix &q)
{
    memset(&dst, 0, sizeof(dst));
    dst.a = p.a * q.a + p.c * q.b;
    dst.c = p.a * q.c + p.c * q.d;
    dst.tx = p.a * q.tx + p.c * q.ty + p.tx;
    dst.b = p.b * q.a + p.d * q.b;
    dst.d = p.b * q.c + p.d * q.d;
    dst.ty = p.b * q.tx + p.d * q.ty + p.ty;
    dst.m15 = 1.0f;
    dst.m10 = 1.0f;
}
static inline void Invert(Matrix &dst, const Matrix &p)
{
    float det = p.a * p.d - p.c * p.b;
    if (det == 0.0f) {
        dst = p;
    } else {
        memset(&dst, 0, sizeof(dst));
        dst.a = p.d / det;
        dst.b = -p.b / det;
        dst.c = -p.c / det;
        dst.d = p.a / det;
        dst.m10 = 1.0f;
        dst.tx = (p.c * p.ty - p.tx * p.d) / det;
        dst.ty = (p.tx * p.b - p.a * p.ty) / det;
        dst.m15 = 1.0f;
    }
}
struct Cxform {
    float rm, gm, bm, am, ra, ga, ba, aa;
    void Compose(const Cxform *c, Cxform *out) const
    {
        out->rm = rm * c->rm;
        out->gm = gm * c->gm;
        out->bm = bm * c->bm;
        out->am = am * c->am;
        out->ra = ra * c->rm + c->ra;
        out->ga = ga * c->gm + c->ga;
        out->ba = ba * c->bm + c->ba;
        out->aa = aa * c->am + c->aa;
    }
};

/* One entry of the movie data's command table: the command's kind and where its data is. */
struct CommandEntry {
    int kind;
    int offset;
};

struct MovieFile {
    char *base;
    int m4;
    Matrix *matrices;
    int m12[2];
    Cxform *cxforms;
    int m24[8];
    CommandEntry *commands;
    int m60[11];
    int *refs;
};

/* A command record, or a matrix or colour-transform reference, inside the movie data. */
struct Record {
    int w[8];
};

class Controller {
public:
    virtual ~Controller() {}
};

/* The movie's range tables: a begin, an end and a count, with 8-byte entries. */
struct Slot8 {
    int a, b;
};
inline void Destroy(Slot8 *last, Slot8 *first)
{
    for (; first != last; ++first)
        ;
}
struct Range8 {
    Slot8 *begin;
    Slot8 *end;
    int count;
    ~Range8() { Destroy(end, begin); }
};

struct Header {
    int w[5];
};

/* The movie's frame and label tables (constructed elsewhere, 0x15acf8). */
struct MovieData {
    MovieData(MovieFile *file, Header *header);
    MovieFile *file;
    Header *header;
    Range8 frames;
    Range8 labels;
    int FindFrame(int label);
};

class MovieController;
struct ChildMovie;

class Host {
public:
    virtual void h0();
    virtual void h4();
    virtual void h8();
    virtual Controller *GetController(int);
    virtual Controller *Find(int);
    virtual void Register(int, Controller *);
    virtual MovieController *CreateChild(MovieController *, MovieFile *, char *, int, int);
    virtual void Release(Controller *);
    virtual Controller *CreateButton(int);
    virtual void *GetScript();
    virtual void h40(int);
    virtual int PendingCount();
    virtual int Pending(int);
    virtual void h52();
};

class Loaded {
public:
    virtual void l0();
    virtual void l4();
    virtual void l8();
    virtual void l12();
    virtual void l16(const void *);
    virtual void l20();
};

class Sound {
public:
    virtual void s0();
    virtual void s4();
    virtual void s8();
    virtual void Play(int, int, float);
    virtual void Stop(int);
};

class Renderer;
class ButtonController;
class Loader {
public:
    virtual void l0();
    virtual void l4();
    virtual void l8();
    virtual void l12();
    virtual void l16();
    virtual void l20();
    virtual void l24();
    virtual void l28();
    virtual void l32();
    virtual void l36(Renderer *, ButtonController *, Matrix *);
    virtual void l40(Renderer *, MovieController *, const int *, const int *, Matrix *);
    virtual ChildMovie *Load(int);
    virtual void Unload(ChildMovie *);
};

class Renderer {
public:
    virtual void r0();
    virtual void r4();
    virtual void r8();
    virtual void r12();
    virtual void r16();
    virtual void r20();
    virtual void r24();
    virtual void r28();
    virtual void r32(const Record *, const Matrix *);
    virtual void r36(const Record *, const Matrix *);
    virtual void r40(const int *, const int *, const Matrix *);
};

class Owner {
public:
    char m0[224];
    Renderer *renderer;
    Sound *sound;
    char m232[4];
    Loader *loader;
    char m240[40];
    bool m280;
};

struct ChildMovie {
    char m0[244];
    MovieController *controller;
    char m248[32];
    bool m280;
};

extern Matrix D_1d82b8;
extern Cxform D_1d82f8;

/* A position and colour transform with the default (identity) values. */
struct Transform {
    Matrix matrix;
    Cxform cxform;
    int m96;
    Transform()
    {
        matrix = D_1d82b8;
        cxform = D_1d82f8;
    }
    void Clear() { m96 = 0; }
    void GetOffset(const Matrix *cur, float *x, float *y) const
    {
        float ax = matrix.tx;
        float ay = matrix.ty;
        *x = cur->tx + ax;
        *y = cur->ty + ay;
    }
    void SetOffset(const Matrix *cur, const float *x, const float *y)
    {
        float nx = *x - cur->tx;
        float ny = *y - cur->ty;
        matrix.tx = nx;
        matrix.ty = ny;
    }
};

class MovieController;

/* A button of the clip (made by the host), linked into the clip's button list. */
class ButtonController : public Controller {
public:
    const Record *command;
    int *cursor;
    const Record *shape;
    char m16[16];
    MovieController *parent;
    ButtonController *prev;
    ButtonController *next;
};

class MovieController : public Controller {
public:
    MovieController(Owner *owner, Host *host, int a, MovieFile *file, Header *header, int id);
    virtual ~MovieController();
    const Record *placedBy;
    int *placedAt;
    Owner *owner;
    Host *host;
    int m20;
    MovieController *next;
    MovieController *prev;
    MovieData data;
    Transform xf;
    int id;
    bool m168;
    bool playing;
    bool jumped;
    bool m171;
    int frame;
    int m176;
    int m180;
    MovieController *children;
    MovieController *childTail;
    ButtonController *buttonTail;
    ButtonController *buttons;
    MovieController *oldChildren;
    int *cursor;
    Matrix *current;
    Matrix world;
    Cxform worldCx;
    int m308;
    int slots[5];
    Loaded *m332;
    ChildMovie *child;
    bool dying;

    bool IsPlaying() const;
    int GetLabelFrame(int label);
    int FindFrame(int label);
    int f_15e0f4() const;
    int GetFrameCount() const;
    MovieController *FindChild(int id, bool deep);
    void OnEvent(const int *event);
    void Update(const Matrix *parent);
    void UpdateChild(MovieController *c);
    void f_15eaa4();
    void f_15eaf0();
    void f_15eb3c();
    void f_15eb88();
    void f_15ebd4();
    void f_15ec14();
    void CmdHostCall();
    void CmdSetSlot();
    void CmdStartSound();
    void CmdStopSound();
    void RunCommand(const Record *cmd, int *cursor);
    void PlaceButton(const CommandEntry *, const Record *cmd, int *cursor);
    void PlaceChild(const CommandEntry *, const Record *cmd, int *cursor);
    void SetSlot(int i, int v);
    int GetSlot(int i);
    void RunSlot(int i);
    void GetPosition(float *x, float *y) const;
    void SetPosition(const float *x, const float *y);
    void ToWorld(float *x, float *y) const;
    void ToLocal(float *x, float *y) const;
    void ToPlaced(float *x, float *y, const Matrix *shape, const Record *a, const Record *b);
    MovieController *Leaf()
    {
        MovieController *c = this;
        for (;;) {
            if (!c->child)
                break;
            c = c->child->controller;
        }
        return c;
    }
    void Stop();
    void Play();
    void GotoFrame(const Record *r);
    void NextFrame();
    void PrevFrame();
    void GotoLabel(const Record *r);
    const Matrix *GetMatrix(const Record *r);
    const Matrix *MatrixByRef(const Record *r);
    const Matrix *MatrixByRefB(const Record *r);
    const Matrix *f_15f8ec(const Record *r);
    const Matrix *f_15f904(const Record *r);
    const Matrix *f_15f91c(const Record *r);
    const Matrix *f_15f934(const Record *r);
    const Cxform *GetCxform(const Record *r);
    const Cxform *f_15f9bc(const Record *r);
    const Cxform *f_15f9e4(const Record *r);
    const Cxform *f_15fa24(const Record *r);
    const Cxform *f_15f9fc(const Record *r);
    const Cxform *CxformDefault(const Record *r);
    const Cxform *f_15fa48(const Record *r);
    MovieController *Clone(MovieController *parent);
    MovieController *CreateNested(int i);
    void Release(bool defer);
    void LoadMovie(int name);
    void Draw();
    void f_160bb4();
    void f_160c00();
    void f_160c4c();
    void f_160c98();
    void f_160ce4();
    void f_160d24();
    void DrawCommand(const Record *cmd, int *cursor);
    void DrawChildRef(const Record *cmd, int *cursor);
    void DrawSubClip(MovieController *m);
    void f_1610c0(const Record *r, const Matrix *parent, Matrix *out);
    void f_16122c(const Record *r, const Matrix *parent, Matrix *out);
    void f_160dec(const Record *cmd, int *cursor);
    void f_16137c(const Record *cmd, int *cursor);
    void f_1616d8(const Record *cmd, int *cursor);
    void f_161950(const Record *cmd, int *cursor);
};

/* A placed object's matrix and colour transform, composed under the clip's world. */
struct Placed {
    Matrix matrix;
    Cxform cxform;
    int m96;
};

typedef void (MovieController::*ShapeHandler)(const Record *, const Matrix *, Matrix *);
extern ShapeHandler D_1d8500[];

typedef const Matrix *(MovieController::*MatrixHandler)(const Record *);
typedef const Cxform *(MovieController::*CxformHandler)(const Record *);
extern MatrixHandler D_1d8398[];
extern CxformHandler D_1d83e8[];

typedef void (MovieController::*KindHandler)(const CommandEntry *, const Record *, int *);
extern KindHandler D_1d8368[];


typedef void (MovieController::*OpHandler)();
extern OpHandler D_1d8480[];
typedef void (MovieController::*DrawHandler)(const Record *, int *);
extern DrawHandler D_1d84d0[];

/* @implements 0x160bb4 us _ZN3swg15MovieController8f_160bb4Ev
   WHAT IT DOES: draw opcode: draws the command the record at the cursor points to, then steps
   over the 16-byte record.
   HOW: finds the command in the movie data at the record's offset and dispatches it by kind.
   WAITS: no
   entry: this; exit: the cursor advanced */
void MovieController::f_160bb4()
{
    int *cur = cursor;
    DrawCommand((const Record *)(data.file->base + cur[1]), cur);
    cursor = cur + 4;
}

/* @implements 0x160c00 us _ZN3swg15MovieController8f_160c00Ev
   WHAT IT DOES: draw opcode: draws the command the record at the cursor points to, then steps
   over the 16-byte record.
   HOW: finds the command in the movie data at the record's offset and dispatches it by kind.
   WAITS: no
   entry: this; exit: the cursor advanced */
void MovieController::f_160c00()
{
    int *cur = cursor;
    DrawCommand((const Record *)(data.file->base + cur[1]), cur);
    cursor = cur + 4;
}

/* @implements 0x160c4c us _ZN3swg15MovieController8f_160c4cEv
   WHAT IT DOES: draw opcode: draws the command the record at the cursor points to, then steps
   over the 16-byte record.
   HOW: finds the command in the movie data at the record's offset and dispatches it by kind.
   WAITS: no
   entry: this; exit: the cursor advanced */
void MovieController::f_160c4c()
{
    int *cur = cursor;
    DrawCommand((const Record *)(data.file->base + cur[1]), cur);
    cursor = cur + 4;
}

/* @implements 0x160c98 us _ZN3swg15MovieController8f_160c98Ev
   WHAT IT DOES: draw opcode: draws the command the record at the cursor points to, then steps
   over the 16-byte record.
   HOW: finds the command in the movie data at the record's offset and dispatches it by kind.
   WAITS: no
   entry: this; exit: the cursor advanced */
void MovieController::f_160c98()
{
    int *cur = cursor;
    DrawCommand((const Record *)(data.file->base + cur[1]), cur);
    cursor = cur + 4;
}

/* @implements 0x160ce4 us _ZN3swg15MovieController8f_160ce4Ev
   WHAT IT DOES: draw opcode: draws the command that is the record itself, then steps over its
   24 bytes.
   WAITS: no
   entry: this; exit: the cursor advanced */
void MovieController::f_160ce4()
{
    int *cur = cursor;
    DrawCommand((const Record *)cur, 0);
    cursor = cur + 6;
}

/* @implements 0x160d24 us _ZN3swg15MovieController8f_160d24Ev
   WHAT IT DOES: draw opcode: the same for a 28-byte record. */
void MovieController::f_160d24()
{
    int *cur = cursor;
    DrawCommand((const Record *)cur, 0);
    cursor = cur + 7;
}

/* @implements 0x160d64 us _ZN3swg15MovieController11DrawCommandEPKNS_6RecordEPi
   WHAT IT DOES: draws one command of the movie data.
   HOW: the command's third word indexes the movie data's command table; the entry's kind picks
   a member function from the draw table (D_1d84d0), called with the command and the cursor when
   the table has one.
   WAITS: no
   entry: this, the command, the cursor it was placed from (or 0); exit: nothing */
void MovieController::DrawCommand(const Record *cmd, int *cur)
{
    const CommandEntry *e = data.file->commands + cmd->w[2];
    DrawHandler h = D_1d84d0[e->kind];
    if (h)
        (this->*h)(cmd, cur);
}

/* @draft 0x160a88 us _ZN3swg15MovieController4DrawEv
   WHAT IT DOES: draws the clip: runs the draw commands of the current frame, then lets the
   attached object and the loaded sub-movie draw.
   HOW: the frame table's entry gives where the frame's command stream starts and how many
   opcodes it holds; each opcode picks a member function from the opcode table (D_1d8480).
   WAITS: no
   entry: this; exit: nothing
   Not exact (9 of 75 words): register roles only. Retail keeps the frame table entry in v1 (the shifted
   frame's register) and the count in v1; ours puts the entry in v0 and the count in a1. */
void MovieController::Draw()
{
    if (!m171)
        return;
    if (m176 < 0)
        return;
    if (m176 >= data.frames.end - data.frames.begin)
        return;
    const Slot8 *e = data.frames.begin + m176;
    cursor = (int *)(data.file->base + e->a);
    int n = e->b;
    for (int i = 0; i < n; i++) {
        int op = *cursor;
        if (D_1d8480[op])
            (this->*D_1d8480[op])();
    }
    if (m332)
        m332->l12();
    if (child)
        f_15bee8(child, m308);
}

/* @draft 0x160dec us _ZN3swg15MovieController8f_160decEPKNS_6RecordEPi
   WHAT IT DOES: draw kind: draws a placed list of shapes under the clip's world matrix and
   colour transform composed with the ones the placing record names.
   HOW: the command's list is a count followed by records linked by offsets; each is drawn through
   the shape-kind table (D_1d8500) with the composed matrix and a matrix to build.
   WAITS: no
   entry: this, the command, the cursor it was placed from (or 0 for the command itself); exit: nothing */
void MovieController::f_160dec(const Record *cmd, int *cur)
{
    const CommandEntry *e = data.file->commands + cmd->w[2];
    const int *list = (const int *)(data.file->base + e->offset);
    Matrix t;
    Placed p;
    Placed *pp = &p;
    const int *rec = list + 1;
    pp->m96 = 0;
    if (!cur)
        cur = (int *)cmd;
    Mul(t, world, *GetMatrix((const Record *)cur));
    const Cxform *c = GetCxform((const Record *)cur);
    worldCx.Compose(c, &pp->cxform);
    if (owner->m280)
        f_15c2a4(owner, pp, &world, cmd->w[4]);
    for (int i = 0; i < list[0]; i++) {
        (this->*D_1d8500[rec[0]])((const Record *)rec, &t, &pp->matrix);
        rec = (const int *)(data.file->base + rec[1]);
    }
}

/* @draft 0x16137c us _ZN3swg15MovieController8f_16137cEPKNS_6RecordEPi
   WHAT IT DOES: draw kind: draws a placed list of shapes through the renderer's list call, under
   the clip's world matrix composed with the placing record's and with the matrix the command's
   list names.
   HOW: the command's list is a count, a matrix index and records linked by offsets; the clip's
   world matrix is multiplied by the placing record's matrix (the command itself when there is
   no cursor) and by the indexed matrix, the colour transforms are composed, and every record
   is drawn with the result.
   WAITS: no
   entry: this, the command, the cursor it was placed from (or 0); exit: nothing */
void MovieController::f_16137c(const Record *cmd, int *cur)
{
    const CommandEntry *e = data.file->commands + cmd->w[2];
    const int *list = (const int *)(data.file->base + e->offset);
    Matrix t;
    Placed p;
    Placed *pp = &p;
    pp->m96 = 0;
    if (!cur)
        cur = (int *)cmd;
    Mul(t, world, *GetMatrix((const Record *)cur));
    const Cxform *c = GetCxform((const Record *)cur);
    worldCx.Compose(c, &pp->cxform);
    const Matrix *m = data.file->matrices + list[1];
    Mul(pp->matrix, t, *m);
    if (owner->m280)
        f_15c2a4(owner, pp, &world, cmd->w[4]);
    const int *rec = list + 2;
    for (int i = 0; i < list[0]; i++) {
        owner->renderer->r40(rec, rec + 6, &pp->matrix);
        rec = (const int *)(data.file->base + rec[0]);
    }
}

/* @draft 0x1616d8 us _ZN3swg15MovieController8f_1616d8EPKNS_6RecordEPi
   WHAT IT DOES: draw kind: when the owner has a loader, hands it the command's list with the
   composed matrix, the clip's id standing in the matrix's depth word during the call.
   WAITS: no
   entry: this, the command, the cursor it was placed from (or 0); exit: nothing */
void MovieController::f_1616d8(const Record *cmd, int *cur)
{
    if (!owner->loader)
        return;
    const CommandEntry *e = data.file->commands + cmd->w[2];
    const int *list = (const int *)(data.file->base + e->offset);
    Placed p;
    p.m96 = 0;
    if (!cur)
        cur = (int *)cmd;
    Mul(p.matrix, world, *GetMatrix((const Record *)cur));
    const Cxform *c = GetCxform((const Record *)cur);
    worldCx.Compose(c, &p.cxform);
    if (owner->m280)
        f_15c2a4(owner, &p, &world, cmd->w[4]);
    float saved = p.matrix.depth;
    p.matrix.depth = (float)id;
    owner->loader->l40(owner->renderer, this, list, list + 7, &p.matrix);
    p.matrix.depth = saved;
}

/* @draft 0x161950 us _ZN3swg15MovieController8f_161950EPKNS_6RecordEPi
   WHAT IT DOES: draw kind: draws a button the command names (the host's controller for the
   command's key, when it is a button and its state flag is set) through the owner's loader.
   WAITS: no
   entry: this, the command, the cursor it was placed from (or 0); exit: nothing */
void MovieController::f_161950(const Record *cmd, int *cur)
{
    if (!owner->loader)
        return;
    Controller *c = host->GetController(cmd->w[1]);
    if (!c)
        return;
    ButtonController *b = dynamic_cast<ButtonController *>(c);
    if (!b)
        return;
    const Record *r = b->shape;
    if (!*f_15c098(owner, 1, r->w[0]))
        return;
    Matrix t;
    Placed p;
    p.m96 = 0;
    if (!cur)
        cur = (int *)cmd;
    Mul(t, world, *GetMatrix((const Record *)cur));
    Mul(p.matrix, t, *(data.file->matrices + r->w[4]));
    const Cxform *cx = GetCxform((const Record *)cur);
    worldCx.Compose(cx, &p.cxform);
    if (owner->m280)
        f_15c2a4(owner, &p, &world, cmd->w[4]);
    owner->loader->l36(owner->renderer, b, &p.matrix);
}

/* @draft 0x161cdc us _ZN3swg15MovieController12DrawChildRefEPKNS_6RecordEPi
   WHAT IT DOES: draw kind: looks the controller the command names up in the host and, when it
   is a movie controller, draws it against this clip's world matrix.
   HOW: dynamic_cast of the host's answer.
   WAITS: no
   entry: this, the command (the controller's key in word 1, the hook argument in word 4), the
   cursor (unused); exit: nothing
   Not exact (size 164, retail 172): retail places the dynamic_cast call block after the return path
   (c != 0 branches forward to it); ours branches around the cast inline. */
void MovieController::DrawChildRef(const Record *cmd, int *)
{
    Controller *c = host->GetController(cmd->w[1]);
    MovieController *m = dynamic_cast<MovieController *>(c);
    if (!m)
        return;
    if (owner->m280)
        f_15c2a4(owner, &m->world, &world, cmd->w[4]);
    m->Draw();
}

/* @implements 0x161d88 us _ZN3swg15MovieController11DrawSubClipEPS0_
   WHAT IT DOES: draws a clip of this one (when it has a frame set) against this clip's world
   matrix.
   WAITS: no
   entry: this, the clip; exit: nothing */
void MovieController::DrawSubClip(MovieController *m)
{
    if (m->f_15e0f4() != -1) {
        if (owner->m280)
            f_15c2a4(owner, &m->world, &world, 0);
        m->Draw();
    }
}

/* @implements 0x1610c0 us _ZN3swg15MovieController8f_1610c0EPKNS_6RecordEPKNS_6MatrixEPS4_
   WHAT IT DOES: draw sub-kind: draws a shape the record names, at the clip's depth, under a
   parent matrix.
   HOW: the shape's matrix (the movie data's matrix whose index is the record's third word) is
   multiplied by the parent into the output matrix, the output's word 3 holds the clip's id
   as a float while the owner's renderer draws, then is put back.
   WAITS: no
   entry: this, the record, the parent matrix, the matrix to build; exit: *out built
   entry: this, the record, the parent matrix, the matrix to build; exit: *out built, the renderer called */
void MovieController::f_1610c0(const Record *r, const Matrix *parent, Matrix *out)
{
    const Matrix *m = data.file->matrices + r->w[2];
    Mul(*out, *parent, *m);
    float saved = out->depth;
    out->depth = (float)id;
    owner->renderer->r32(r, out);
    out->depth = saved;
}

/* @implements 0x16122c us _ZN3swg15MovieController8f_16122cEPKNS_6RecordEPKNS_6MatrixEPS4_
   WHAT IT DOES: draw sub-kind: the same with the renderer's next draw call, and without the
   depth word.
   WAITS: no
   entry: this, the record, the parent matrix, the matrix to build; exit: *out built */
void MovieController::f_16122c(const Record *r, const Matrix *parent, Matrix *out)
{
    const Matrix *m = data.file->matrices + r->w[2];
    Mul(*out, *parent, *m);
    owner->renderer->r36(r, out);
}

}
