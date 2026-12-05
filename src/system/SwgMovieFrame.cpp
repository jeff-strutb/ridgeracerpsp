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
int f_15c098(void *, int, int);
void f_15bbac(void *, const void *);
void f_16091c(void *, unsigned int);
void f_15bee8(void *, int);
void f_15c2a4(void *, const void *, const void *, int);
}

namespace swg {

struct Matrix {
    float f[16];
    Matrix Inverse() const
    {
        float det = f[0] * f[5] - f[4] * f[1];
        Matrix r;
        if (det == 0.0f) {
            r = *this;
        } else {
            memset(&r, 0, sizeof(r));
            r.f[0] = f[5] / det;
            r.f[1] = -f[1] / det;
            r.f[4] = -f[4] / det;
            r.f[5] = f[0] / det;
            r.f[10] = 1.0f;
            r.f[12] = (f[4] * f[13] - f[12] * f[5]) / det;
            r.f[13] = (f[12] * f[1] - f[0] * f[13]) / det;
            r.f[15] = 1.0f;
        }
        return r;
    }
    void Apply(float *x, float *y) const
    {
        float px = *x;
        float py = *y;
        *x = f[0] * px + f[4] * py + f[12];
        *y = f[1] * px + f[5] * py + f[13];
    }
};
static inline void Mul(Matrix &d, const Matrix &a, const Matrix &b)
{
    memset(&d, 0, sizeof(d));
    d.f[12] = a.f[0] * b.f[12] + a.f[4] * b.f[13] + a.f[12];
    d.f[0] = a.f[0] * b.f[0] + a.f[4] * b.f[1];
    d.f[4] = a.f[0] * b.f[4] + a.f[4] * b.f[5];
    d.f[13] = a.f[1] * b.f[12] + a.f[5] * b.f[13] + a.f[13];
    d.f[1] = a.f[1] * b.f[0] + a.f[5] * b.f[1];
    d.f[5] = a.f[1] * b.f[4] + a.f[5] * b.f[5];
    d.f[10] = 1.0f;
    d.f[15] = 1.0f;
}
static inline void Invert(Matrix &d, const Matrix &a)
{
    float det = a.f[0] * a.f[5] - a.f[4] * a.f[1];
    if (det == 0.0f) {
        d = a;
    } else {
        memset(&d, 0, sizeof(d));
        d.f[0] = a.f[5] / det;
        d.f[1] = -a.f[1] / det;
        d.f[4] = -a.f[4] / det;
        d.f[5] = a.f[0] / det;
        d.f[10] = 1.0f;
        d.f[12] = (a.f[4] * a.f[13] - a.f[12] * a.f[5]) / det;
        d.f[13] = (a.f[12] * a.f[1] - a.f[0] * a.f[13]) / det;
        d.f[15] = 1.0f;
    }
}
struct Cxform {
    float f[8];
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
    virtual void l36();
    virtual void l40();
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
        float ax = matrix.f[12];
        float ay = matrix.f[13];
        *x = cur->f[12] + ax;
        *y = cur->f[13] + ay;
    }
    void SetOffset(const Matrix *cur, const float *x, const float *y)
    {
        float nx = *x - cur->f[12];
        float ny = *y - cur->f[13];
        matrix.f[12] = nx;
        matrix.f[13] = ny;
    }
};

class MovieController;

/* A button of the clip (made by the host), linked into the clip's button list. */
class ButtonController : public Controller {
public:
    const Record *command;
    int *cursor;
    char m12[20];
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
};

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

/* @draft 0x1610c0 us _ZN3swg15MovieController8f_1610c0EPKNS_6RecordEPKNS_6MatrixEPS4_
   WHAT IT DOES: draw sub-kind: draws a shape the record names, at the clip's depth, under a
   parent matrix.
   HOW: the shape's matrix (the movie data's matrix whose index is the record's third word) is
   multiplied by the parent into the output matrix, the output's word 3 holds the clip's id
   as a float while the owner's renderer draws, then is put back.
   WAITS: no
   entry: this, the record, the parent matrix, the matrix to build; exit: *out built
   Not exact (compiled 392 bytes, retail 364): the structure matches; the multiply schedules 7 words
   longer (retail's store order 0,16,4,48,20,52 differs from the source order tried). */
void MovieController::f_1610c0(const Record *r, const Matrix *parent, Matrix *out)
{
    const Matrix *m = data.file->matrices + r->w[2];
    Mul(*out, *parent, *m);
    float saved = out->f[3];
    out->f[3] = (float)id;
    owner->renderer->r32(r, out);
    out->f[3] = saved;
}

/* @draft 0x16122c us _ZN3swg15MovieController8f_16122cEPKNS_6RecordEPKNS_6MatrixEPS4_
   WHAT IT DOES: draw sub-kind: the same with the renderer's next draw call, and without the
   depth word. */
void MovieController::f_16122c(const Record *r, const Matrix *parent, Matrix *out)
{
    const Matrix *m = data.file->matrices + r->w[2];
    Mul(*out, *parent, *m);
    owner->renderer->r36(r, out);
}

}
