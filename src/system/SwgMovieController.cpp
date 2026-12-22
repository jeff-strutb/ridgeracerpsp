/* The movie controller object file (retail 0x15d9d4 to 0x15fc18): swg::MovieController, the
   playback state of one Flash-style movie clip of the SWG player. It owns the clip's command
   list (a cursor into the movie data), a position matrix and colour transform, its child clips
   and buttons and the loaded sub-movie, and runs the commands through tables of member-function
   pointers (the cursor opcodes, then the command kinds, then the matrix and colour-transform
   references the commands carry). Also here: the play, stop and frame jumps the movie's
   actions use, and the point conversions between screen and clip space. */

extern "C" {
void _ZdlPv(void *);
void *memset(void *, int, unsigned int);
/* Runs a script of the movie on a clip (src/system/ReplayStream.cpp). */
void RunReplayScript(void *, int, void *);
int MovieFindName(void *, int, int) __asm__("_ZN3swg5Movie8FindNameEiPKc");
int MovieGetString(void *, int, int) __asm__("_ZN3swg5Movie9GetStringEii");
void MovieOnEvent(void *, const void *) __asm__("_ZN3swg5Movie7OnEventEPKNS_5EventE");
void FireEventTable(void *, unsigned int) __asm__("_Z14FireEventTableP10EventTablej");
void MovieUpdate(void *, float) __asm__("_ZN3swg5Movie6UpdateEf");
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
    dst.m15 = 1.0f;
    dst.m10 = 1.0f;
    dst.b = p.b * q.a + p.d * q.b;
    dst.d = p.b * q.c + p.d * q.d;
    dst.ty = p.b * q.tx + p.d * q.ty + p.ty;
}
/* The product again, with the two ones written first. */
static inline void smc01Product(Matrix &dst, const Matrix &p, const Matrix &q)
{
    memset(&dst, 0, sizeof(dst));
    dst.m15 = 1.0f;
    dst.m10 = 1.0f;
    dst.a = p.a * q.a + p.c * q.b;
    dst.c = p.a * q.c + p.c * q.d;
    dst.tx = p.a * q.tx + p.c * q.ty + p.tx;
    dst.b = p.b * q.a + p.d * q.b;
    dst.d = p.b * q.c + p.d * q.d;
    dst.ty = p.b * q.tx + p.d * q.ty + p.ty;
}
static inline void Invert(Matrix &dst, const Matrix &p)
{
    float det = p.a * p.d - p.c * p.b;
    if (det != 0.0f) {
        memset(&dst, 0, sizeof(dst));
        dst.a = p.d / det;
        dst.c = -p.c / det;
        dst.tx = (p.c * p.ty - p.tx * p.d) / det;
        dst.b = -p.b / det;
        dst.d = p.a / det;
        dst.ty = (p.tx * p.b - p.a * p.ty) / det;
        dst.m15 = 1.0f;
        dst.m10 = 1.0f;
    } else {
        dst = p;
    }
}
struct Cxform {
    float rm, gm, bm, am, ra, ga, ba, aa;
    /* The same product, each channel's scale and offset together. */
    void Product(const Cxform &a, const Cxform &c)
    {
        rm = a.rm * c.rm;
        ra = a.ra * c.rm + c.ra;
        gm = a.gm * c.gm;
        ga = a.ga * c.gm + c.ga;
        bm = a.bm * c.bm;
        ba = a.ba * c.bm + c.ba;
        am = a.am * c.am;
        aa = a.aa * c.am + c.aa;
    }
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

class Owner {
public:
    char m0[228];
    Sound *sound;
    char m232[4];
    Loader *loader;
    char m240[40];
    bool modesEnabled;
};

struct ChildMovie {
    char m0[244];
    MovieController *controller;
    char m248[32];
    bool modesEnabled;
};

extern "C" Matrix g_movieIdentityMatrix;
extern "C" Cxform g_movieIdentityCxform;

/* A position and colour transform with the default (identity) values. */
struct Transform {
    Matrix matrix;
    Cxform cxform;
    float mode;
    Transform()
    {
        matrix = g_movieIdentityMatrix;
        cxform = g_movieIdentityCxform;
    }
    void Clear() { mode = 0; }
    void SetMatrix(const Matrix &m) { matrix = m; }
    void SetCxform(const Cxform &c) { cxform = c; }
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
    int parentClip;
    MovieController *next;
    MovieController *prev;
    MovieData data;
    Transform xf;
    int id;
    bool started;
    bool playing;
    bool jumped;
    bool visible;
    int frame;
    int shownFrame;
    int scriptedFrame;
    MovieController *children;
    MovieController *childTail;
    ButtonController *buttonTail;
    ButtonController *buttons;
    MovieController *oldChildren;
    int *cursor;
    Matrix *current;
    Matrix world;
    Cxform worldCx;
    int mode;
    int slots[5];
    Loaded *attachment;
    ChildMovie *child;
    bool dying;

    bool IsPlaying() const;
    int GetLabelFrame(int label);
    int FindFrame(int label);
    int GetShownFrame() const;
    int GetFrameCount() const;
    MovieController *FindChild(int id, bool deep);
    void OnEvent(const int *event);
    void Update(const Matrix *parent);
    void UpdateChild(MovieController *c);
    void RunMatrixRefCxformRef();
    void RunMatrixRefCxformIndex();
    void RunMatrixIndexCxformRef();
    void RunMatrixIndexCxformIndex();
    void RunInlineMatrix();
    void RunInlineMatrixCxform();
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
    const Matrix *MatrixAtWord3(const Record *r);
    const Matrix *MatrixAtWord2(const Record *r);
    const Matrix *MatrixAtWord5(const Record *r);
    const Matrix *MatrixAtWord5B(const Record *r);
    const Cxform *GetCxform(const Record *r);
    const Cxform *CxformByRefWord3(const Record *r);
    const Cxform *CxformAtWord3(const Record *r);
    const Cxform *CxformAtWord3B(const Record *r);
    const Cxform *CxformByRefWord2(const Record *r);
    const Cxform *CxformDefault(const Record *r);
    const Cxform *CxformAtWord6(const Record *r);
    MovieController *Clone(MovieController *parent);
    MovieController *CreateNested(int i);
    void Release(bool defer);
    void LoadMovie(int name);
};

typedef const Matrix *(MovieController::*MatrixHandler)(const Record *);
typedef const Cxform *(MovieController::*CxformHandler)(const Record *);
extern "C" MatrixHandler g_matrixKinds[];
extern "C" CxformHandler g_cxformKinds[];

typedef void (MovieController::*OpHandler)();
extern "C" OpHandler g_runOpcodes[];

typedef void (MovieController::*KindHandler)(const CommandEntry *, const Record *, int *);
extern "C" KindHandler g_runKinds[];

/* @implements 0x15d9d4 us _ZN3swg15MovieControllerC2EPNS_5OwnerEPNS_4HostEiPNS_9MovieFileEPNS_6HeaderEi
   WHAT IT DOES: builds a movie controller (base object version).
   HOW: member initialisers, then the stores. The last user of `this` among the three tail stores is
   the one sched1 issues first, so `dying` is written last; typing xf.mode as float, like the colour
   transform it follows, puts its store where retail has it.
   WAITS: no
   entry: this, owner, host, a, file, header, id; exit: nothing */
/* @implements 0x15db40 us _ZN3swg15MovieControllerC1EPNS_5OwnerEPNS_4HostEiPNS_9MovieFileEPNS_6HeaderEi
   WHAT IT DOES: the same constructor (complete object version). */
MovieController::MovieController(Owner *o, Host *h, int a, MovieFile *f, Header *hd, int i)
    : placedBy(0), placedAt(0), owner(o), host(h), parentClip(a), next(0), prev(0), data(f, hd)
{
    id = i;
    started = 0;
    playing = 1;
    jumped = 0;
    xf.Clear();
    visible = 1;
    frame = -1;
    shownFrame = -1;
    scriptedFrame = -1;
    children = 0;
    childTail = 0;
    buttonTail = 0;
    buttons = 0;
    current = &g_movieIdentityMatrix;
    mode = 0;
    int *p = slots;
    for (int n = 5; n--;)
        *p++ = -1;
    attachment = 0;
    child = 0;
    dying = 0;
}

/* @implements 0x15dcac us _ZN3swg15MovieControllerD2Ev
   WHAT IT DOES: takes a movie controller down: releases its child clips to the host, the
   attached object and the loaded sub-movie, then the frame and label tables.
   HOW: walks the child list reading each node's next link before releasing the node.
   WAITS: no
   entry: this; exit: nothing */
/* @implements 0x15dddc us _ZN3swg15MovieControllerD1Ev
   WHAT IT DOES: the same destructor (complete object version). */
/* @implements 0x15df0c us _ZN3swg15MovieControllerD0Ev
   WHAT IT DOES: the same destructor, then frees the object (deleting version). */
MovieController::~MovieController()
{
    for (MovieController *n = children; n;) {
        MovieController *cur = n;
        n = n->next;
        host->Release(cur);
    }
    if (attachment)
        attachment->l20();
    if (child)
        owner->loader->Unload(child);
}

/* @implements 0x15e044 us _ZNK3swg15MovieController9IsPlayingEv
   WHAT IT DOES: whether the clip is playing; a clip with a loaded sub-movie answers for it.
   HOW: recurses into the sub-movie's controller.
   WAITS: no
   entry: this; exit: the playing flag */
bool MovieController::IsPlaying() const
{
    if (child)
        return child->controller->IsPlaying();
    return playing;
}

/* @implements 0x15e078 us _ZN3swg15MovieController13GetLabelFrameEi
   WHAT IT DOES: the frame a label names in the innermost sub-movie, or -1 when the label is
   unknown.
   HOW: recurses into the sub-movie; asks the owner for the label's id, then the movie data
   for the frame.
   WAITS: no
   entry: this, the label; exit: the frame or -1 */
int MovieController::GetLabelFrame(int label)
{
    if (child)
        return child->controller->GetLabelFrame(label);
    int id = MovieFindName(owner, 0, label);
    if (id == -1)
        return -1;
    return FindFrame(id);
}

/* @implements 0x15e0d8 us _ZN3swg15MovieController9FindFrameEi
   WHAT IT DOES: looks a frame up in the movie data's tables.
   HOW: forwards to the movie data.
   WAITS: no
   entry: this, the label id; exit: the frame */
int MovieController::FindFrame(int label)
{
    return data.FindFrame(label);
}

/* @implements 0x15e0f4 us _ZNK3swg15MovieController13GetShownFrameEv
   WHAT IT DOES: returns the clip's shownFrame word, or the sub-movie's when one is loaded.
   HOW: recurses into the sub-movie's controller.
   WAITS: no
   entry: this; exit: shownFrame */
int MovieController::GetShownFrame() const
{
    if (child)
        return child->controller->GetShownFrame();
    return shownFrame;
}

/* @implements 0x15e128 us _ZNK3swg15MovieController13GetFrameCountEv
   WHAT IT DOES: the number of frames of the clip, or of the sub-movie when one is loaded.
   HOW: recurses into the sub-movie; otherwise the frame table's length.
   WAITS: no
   entry: this; exit: the frame count */
int MovieController::GetFrameCount() const
{
    if (child)
        return child->controller->GetFrameCount();
    return data.frames.end - data.frames.begin;
}

/* @implements 0x15e168 us _ZN3swg15MovieController9FindChildEib
   WHAT IT DOES: finds a child clip by its id, looking down through the children too when
   asked.
   HOW: walks the child list; when deep, recurses into each child that does not match.
   WAITS: no
   entry: this, the id, deep; exit: the child or 0 */
MovieController *MovieController::FindChild(int i, bool deep)
{
    for (MovieController *c = children; c; c = c->next) {
        if (c->id == i)
            return c;
        if (deep) {
            MovieController *r = c->FindChild(i, deep);
            if (r)
                return r;
        }
    }
    return 0;
}

/* @implements 0x15e1f0 us _ZN3swg15MovieController7OnEventEPKi
   WHAT IT DOES: delivers an input event to the clip: its children, the attached object and
   the sub-movie get it first; a press (kind 5) is then passed to every button with bit 0x1000
   set and runs the press script slot, a release (kind 6) runs the release script slot.
   HOW: recurses into the child list, then switches on the event's kind.
   WAITS: no
   entry: this, the event (kind, key byte); exit: nothing */
void MovieController::OnEvent(const int *event)
{
    for (MovieController *c = children; c; c = c->next)
        c->OnEvent(event);
    if (attachment)
        attachment->l16(event);
    if (child)
        MovieOnEvent(child, event);
    if (event[0] == 5) {
        for (ButtonController *b = buttons; b; b = b->next)
            FireEventTable(b, ((const unsigned char *)event)[4] | 0x1000);
        RunSlot(3);
    } else if (event[0] == 6) {
        RunSlot(4);
    }
}

/* @implements 0x15e2e0 us _ZN3swg15MovieController6UpdateEPKNS_6MatrixE
   WHAT IT DOES: advances the clip by one tick against its parent's world transform: steps the
   frame, composes the world matrix and colour transform from the parent's and the placing
   record's, rebuilds the child and button lists by running the current frame's cursor commands
   (repeating while a command jumped to another frame), hands the host the pending script events,
   then applies the clip's own transform, updates the children and the sub-movie and runs the
   frame script slot.
   HOW: the frame's command stream is walked through the cursor opcode table (g_runOpcodes); the
   previous frame's children are released after the new ones are placed. The colour product works
   channel by channel, scale and offset together; the sub-movie's matrix and colours are set by
   two calls.
   WAITS: no
   entry: this, the parent's matrix, colour transform and flag word (read through one pointer);
   exit: nothing */
void MovieController::Update(const Matrix *parent)
{
    const Transform *par = (const Transform *)parent;
    if (IsPlaying() && !jumped)
        frame++;
    const Record *r = (const Record *)placedAt;
    if (!r)
        r = placedBy;
    if (r) {
        const Matrix *m = GetMatrix(r);
        current = (Matrix *)m;
        Mul(world, par->matrix, *m);
        par->cxform.Compose(GetCxform(r), &worldCx);
    } else {
        current = &g_movieIdentityMatrix;
        world = par->matrix;
        worldCx = par->cxform;
    }
    do {
        if (frame < 0 || frame >= data.frames.end - data.frames.begin)
            frame = 0;
        oldChildren = children;
        children = 0;
        childTail = 0;
        buttonTail = 0;
        buttons = 0;
        host->h8();
        host->h52();
        if (started)
            shownFrame = frame;
        else
            shownFrame = 0;
        const Slot8 *e = data.frames.begin + shownFrame;
        int n = e->b;
        int a = e->a;
        cursor = (int *)(data.file->base + a);
        for (int i = 0; i < n; i++) {
            int op = *cursor;
            (this->*g_runOpcodes[op])();
        }
        for (MovieController *n2 = oldChildren; n2;) {
            MovieController *cur = n2;
            n2 = n2->next;
            host->Release(cur);
        }
        if (!started) {
            RunSlot(0);
            started = 1;
        }
        int cnt = host->PendingCount();
        if (cnt > 0) {
            if (scriptedFrame != shownFrame || jumped) {
                for (int i = 0; i < cnt; i++)
                    RunReplayScript(host->GetScript(), host->Pending(i), this);
                scriptedFrame = shownFrame;
            }
            host->h52();
        } else {
            scriptedFrame = -1;
        }
    } while (shownFrame != frame);
    Matrix t;
    smc01Product(t, world, xf.matrix);
    world = t;
    Cxform tmp;
    tmp.Product(worldCx, xf.cxform);
    worldCx = tmp;
    for (MovieController *c = children; c; c = c->next)
        c->Update(&world);
    if (attachment)
        attachment->l8();
    if (child) {
        Transform &to = child->controller->xf;
        to.SetMatrix(world);
        to.SetCxform(worldCx);
        MovieUpdate(child, 1.0f);
    }
    RunSlot(2);
    if (shownFrame == frame)
        jumped = 0;
}

/* @implements 0x15ea7c us _ZN3swg15MovieController11UpdateChildEPS0_
   WHAT IT DOES: updates a child clip against this clip's world matrix.
   HOW: calls the child's update with the matrix at +212.
   WAITS: no
   entry: this, the child; exit: nothing */
void MovieController::UpdateChild(MovieController *c)
{
    c->Update(&world);
}

/* @implements 0x15eaa4 us _ZN3swg15MovieController21RunMatrixRefCxformRefEv
   WHAT IT DOES: cursor opcode: runs the command the record at the cursor points to, then
   steps over the 16-byte record.
   HOW: finds the command in the movie data at the record's offset and dispatches it.
   WAITS: no
   entry: this; exit: the cursor advanced */
void MovieController::RunMatrixRefCxformRef()
{
    int *cur = cursor;
    RunCommand((const Record *)(data.file->base + cur[1]), cur);
    cursor = cur + 4;
}

/* @implements 0x15eaf0 us _ZN3swg15MovieController23RunMatrixRefCxformIndexEv
   WHAT IT DOES: cursor opcode 1: the same as opcode 0 (RunMatrixRefCxformRef). */
void MovieController::RunMatrixRefCxformIndex()
{
    int *cur = cursor;
    RunCommand((const Record *)(data.file->base + cur[1]), cur);
    cursor = cur + 4;
}

/* @implements 0x15eb3c us _ZN3swg15MovieController23RunMatrixIndexCxformRefEv
   WHAT IT DOES: cursor opcode 2: the same as opcode 0 (RunMatrixRefCxformRef). */
void MovieController::RunMatrixIndexCxformRef()
{
    int *cur = cursor;
    RunCommand((const Record *)(data.file->base + cur[1]), cur);
    cursor = cur + 4;
}

/* @implements 0x15eb88 us _ZN3swg15MovieController25RunMatrixIndexCxformIndexEv
   WHAT IT DOES: cursor opcode 3: the same as opcode 0 (RunMatrixRefCxformRef). */
void MovieController::RunMatrixIndexCxformIndex()
{
    int *cur = cursor;
    RunCommand((const Record *)(data.file->base + cur[1]), cur);
    cursor = cur + 4;
}

/* @implements 0x15ebd4 us _ZN3swg15MovieController15RunInlineMatrixEv
   WHAT IT DOES: cursor opcode: runs the command that is the record itself, then steps over
   its 24 bytes.
   HOW: dispatches the cursor as the command, with no placing cursor.
   WAITS: no
   entry: this; exit: the cursor advanced */
void MovieController::RunInlineMatrix()
{
    int *cur = cursor;
    RunCommand((const Record *)cur, 0);
    cursor = cur + 6;
}

/* @implements 0x15ec14 us _ZN3swg15MovieController21RunInlineMatrixCxformEv
   WHAT IT DOES: cursor opcode: the same for a 28-byte record. */
void MovieController::RunInlineMatrixCxform()
{
    int *cur = cursor;
    RunCommand((const Record *)cur, 0);
    cursor = cur + 7;
}

/* @implements 0x15ec54 us _ZN3swg15MovieController11CmdHostCallEv
   WHAT IT DOES: cursor opcode: calls the host's slot 40 with the record's argument, then
   steps over the 8-byte record.
   WAITS: no
   entry: this; exit: the cursor advanced */
void MovieController::CmdHostCall()
{
    int *cur = cursor;
    host->h40(cur[1]);
    cursor = cur + 2;
}

/* @implements 0x15ec9c us _ZN3swg15MovieController10CmdSetSlotEv
   WHAT IT DOES: cursor opcode: looks the controller the record names up in the host, and when
   it is a movie controller sets one of its script slots; then steps over the 16-byte record.
   HOW: dynamic_cast of the host's answer to MovieController.
   WAITS: no
   entry: this; exit: the cursor advanced */
void MovieController::CmdSetSlot()
{
    int *cur = cursor;
    Controller *c = host->GetController(cur[1]);
    if (c) {
        MovieController *m = dynamic_cast<MovieController *>(c);
        if (m)
            m->SetSlot(cur[2], cur[3]);
    }
    cursor = cur + 4;
}

/* @implements 0x15ed1c us _ZN3swg15MovieController13CmdStartSoundEv
   WHAT IT DOES: cursor opcode: starts the sound the record names on the owner's sound player
   (when it has one) at volume 0, then steps over the 8-byte record.
   WAITS: no
   entry: this; exit: the cursor advanced */
void MovieController::CmdStartSound()
{
    int *cur = cursor;
    Owner *o = owner;
    Sound *s = o->sound;
    const CommandEntry *e = data.file->commands + cur[1];
    int off = e->offset;
    const int *name = (const int *)(data.file->base + off);
    if (s)
        s->Play(MovieGetString(o, 7, *name), 1, 0.0f);
    cursor = cur + 2;
}

/* @implements 0x15edb0 us _ZN3swg15MovieController12CmdStopSoundEv
   WHAT IT DOES: cursor opcode: stops the sound the record names, then steps over the 8-byte
   record.
   WAITS: no
   entry: this; exit: the cursor advanced */
void MovieController::CmdStopSound()
{
    int *cur = cursor;
    Owner *o = owner;
    Sound *s = o->sound;
    const CommandEntry *e = data.file->commands + cur[1];
    int off = e->offset;
    const int *name = (const int *)(data.file->base + off);
    if (s)
        s->Stop(MovieGetString(o, 7, *name));
    cursor = cur + 2;
}

/* @implements 0x15ee3c us _ZN3swg15MovieController10RunCommandEPKNS_6RecordEPi
   WHAT IT DOES: runs one command of the movie data.
   HOW: the command's third word indexes the movie data's command table; the entry's kind
   picks a member function from the kind table (g_runKinds), which is called with the entry,
   the command and the cursor when the table has one.
   WAITS: no
   entry: this, the command, the cursor it was placed from (or 0); exit: nothing */
void MovieController::RunCommand(const Record *cmd, int *cur)
{
    const CommandEntry *e = data.file->commands + cmd->w[2];
    KindHandler h = g_runKinds[e->kind];
    if (h)
        (this->*h)(e, cmd, cur);
}

/* @implements 0x15eed0 us _ZN3swg15MovieController11PlaceButtonEPKNS_12CommandEntryEPKNS_6RecordEPi
   WHAT IT DOES: command kind 1: places a button. The host makes the button object from the name
   the command's data holds, the button is told what placed it and registered with the host
   under the command's key, and it joins the button list.
   HOW: the button list is doubly linked with the newest button at the head.
   WAITS: no
   entry: this, the command table entry (unused), the command, the cursor; exit: nothing */
void MovieController::PlaceButton(const CommandEntry *, const Record *cmd, int *cur)
{
    MovieFile *f = data.file;
    const CommandEntry *e = f->commands + cmd->w[2];
    int off = e->offset;
    ButtonController *b = (ButtonController *)host->CreateButton(*(int *)(f->base + off));
    if (b) {
        b->cursor = cur;
        b->command = cmd;
        b->parent = this;
        host->Register(cmd->w[1], b);
        b->prev = 0;
        b->next = buttons;
        if (buttons)
            buttons->prev = b;
        buttons = b;
        if (!buttonTail)
            buttonTail = b;
    }
}

/* @implements 0x15ef9c us _ZN3swg15MovieController10PlaceChildEPKNS_12CommandEntryEPKNS_6RecordEPi
   WHAT IT DOES: command kind 2: places a child clip. When the host already has a clip under
   the command's key that is a movie controller built from the same data and id, that old clip
   is taken out of the list of last frame's children and reused; otherwise the host builds a
   new one. The clip is told what placed it, registered under the key and appended to the
   child list.
   HOW: dynamic_cast of the host's answer; both child lists are doubly linked.
   WAITS: no
   entry: this, the command table entry (unused), the command, the cursor; exit: nothing */
void MovieController::PlaceChild(const CommandEntry *, const Record *cmd, int *cur)
{
    MovieFile *f = data.file;
    const CommandEntry *e = f->commands + cmd->w[2];
    int off = e->offset;
    char *header = f->base + off;
    MovieController *c = 0;
    Controller *o = host->Find(cmd->w[1]);
    if (o) {
        c = dynamic_cast<MovieController *>(o);
        if (c) {
            if (c->data.header == (Header *)header && c->id == cmd->w[3]) {
                if (c->prev)
                    c->prev->next = c->next;
                if (c->next)
                    c->next->prev = c->prev;
                if (c == oldChildren)
                    oldChildren = c->next;
            } else {
                c = 0;
            }
        }
    }
    if (!c)
        c = host->CreateChild(this, data.file, header, cmd->w[3], 0);
    c->placedAt = cur;
    c->placedBy = cmd;
    host->Register(cmd->w[1], c);
    c->next = 0;
    c->prev = childTail;
    if (childTail)
        childTail->next = c;
    childTail = c;
    if (!children)
        children = c;
}

/* @implements 0x15f10c us _ZN3swg15MovieController7SetSlotEii
   WHAT IT DOES: sets one of the clip's five script slots (the id of the script to run for an
   event; -1 for none).
   WAITS: no
   entry: this, the slot, the script id; exit: nothing */
void MovieController::SetSlot(int i, int v)
{
    int *p = slots + i;
    *p = v;
}

/* @implements 0x15f11c us _ZN3swg15MovieController7GetSlotEi
   WHAT IT DOES: the script id in one of the clip's five script slots.
   WAITS: no
   entry: this, the slot; exit: the script id */
int MovieController::GetSlot(int i)
{
    int *p = slots + i;
    return *p;
}

/* @implements 0x15f12c us _ZN3swg15MovieController7RunSlotEi
   WHAT IT DOES: runs the script held in a slot, when it has one, on this clip.
   HOW: asks the host for its script context and hands it the id and this clip.
   WAITS: no
   entry: this, the slot; exit: nothing */
void MovieController::RunSlot(int i)
{
    int *p = slots + i;
    int s = *p;
    if (s != -1)
        RunReplayScript(host->GetScript(), s, this);
}

/* @implements 0x15f190 us _ZNK3swg15MovieController11GetPositionEPfS1_
   WHAT IT DOES: the clip's position: its own offset plus the current matrix's.
   WAITS: no
   entry: this, where to put x and y; exit: *x and *y */
void MovieController::GetPosition(float *x, float *y) const
{
    xf.GetOffset(current, x, y);
}

/* @implements 0x15f1bc us _ZN3swg15MovieController11SetPositionEPKfS2_
   WHAT IT DOES: moves the clip so that its position (the current matrix's offset plus its
   own) is the given x and y.
   WAITS: no
   entry: this, the x and y to set; exit: nothing */
void MovieController::SetPosition(const float *x, const float *y)
{
    xf.SetOffset(current, x, y);
}

/* @implements 0x15f1e8 us _ZNK3swg15MovieController7ToWorldEPfS1_
   WHAT IT DOES: converts a point in the clip's own space to the screen by the world matrix.
   HOW: x' = a x + c y + tx, y' = b x + d y + ty.
   WAITS: no
   entry: this, the point (x, y) read and replaced; exit: *x and *y */
void MovieController::ToWorld(float *x, float *y) const
{
    world.Apply(x, y);
}

/* @implements 0x15f238 us _ZNK3swg15MovieController7ToLocalEPfS1_
   WHAT IT DOES: converts a screen point to the clip's own space: the inverse of ToWorld.
   HOW: builds the inverse of the world matrix's 2 by 2 part and offset in a local (the matrix
   itself when its determinant is 0) and applies it to the point.
   WAITS: no
   entry: this, the point (x, y) read and replaced; exit: *x and *y */
void MovieController::ToLocal(float *x, float *y) const
{
    Matrix inv;
    Invert(inv, world);
    inv.Apply(x, y);
}

/* @implements 0x15f3bc us _ZN3swg15MovieController8ToPlacedEPfS1_PKNS_6MatrixEPKNS_6RecordES7_
   WHAT IT DOES: converts a screen point into the space of a shape placed in this clip.
   HOW: the clip's world matrix is multiplied by the matrix the placing record stands for (the
   cursor record when there is one, else the command; with neither the product is left unset)
   and by the shape's own matrix; the inverse of the product (the product itself when its
   determinant is 0) is applied to the point.
   WAITS: no
   entry: this, the point (x, y) read and replaced, the shape's matrix, the command, the cursor
   record; exit: *x and *y */
void MovieController::ToPlaced(float *x, float *y, const Matrix *shape, const Record *a, const Record *b)
{
    Matrix placed;
    Matrix product;
    Matrix inv;
    const Record *r = b;
    if (!r)
        r = a;
    if (r) {
        const Matrix *m = GetMatrix(r);
        Mul(placed, world, *m);
    }
    smc01Product(product, placed, *shape);
    Invert(inv, product);
    inv.Apply(x, y);
}

/* @implements 0x15f6dc us _ZN3swg15MovieController4StopEv
   WHAT IT DOES: stops the clip (or the innermost loaded sub-movie).
   HOW: recurses into the sub-movie; otherwise clears the playing flag.
   WAITS: no
   entry: this; exit: nothing */
void MovieController::Stop()
{
    if (child)
        child->controller->Stop();
    else
        playing = 0;
}

/* @implements 0x15f6f8 us _ZN3swg15MovieController4PlayEv
   WHAT IT DOES: starts the clip (or the innermost loaded sub-movie) playing.
   HOW: recurses into the sub-movie; otherwise sets the playing flag.
   WAITS: no
   entry: this; exit: nothing */
void MovieController::Play()
{
    if (child)
        child->controller->Play();
    else
        playing = 1;
}

/* @implements 0x15f714 us _ZN3swg15MovieController9GotoFrameEPKNS_6RecordE
   WHAT IT DOES: the movie action "go to frame and stop": on the innermost loaded sub-movie,
   marks a jump to the frame the record names and stops the clip.
   WAITS: no
   entry: this, the action record (the frame in its first word); exit: nothing */
void MovieController::GotoFrame(const Record *r)
{
    MovieController *c = Leaf();
    c->jumped = 1;
    c->frame = r->w[0];
    c->Stop();
}

/* @implements 0x15f754 us _ZN3swg15MovieController9NextFrameEv
   WHAT IT DOES: the movie action "next frame": on the innermost loaded sub-movie, marks a jump
   to the following frame and stops the clip. */
void MovieController::NextFrame()
{
    MovieController *c = Leaf();
    c->jumped = 1;
    c->frame++;
    c->Stop();
}

/* @implements 0x15f798 us _ZN3swg15MovieController9PrevFrameEv
   WHAT IT DOES: the movie action "previous frame": on the innermost loaded sub-movie, marks a
   jump to the preceding frame and stops the clip. */
void MovieController::PrevFrame()
{
    MovieController *c = Leaf();
    c->jumped = 1;
    c->frame--;
    c->Stop();
}

/* @implements 0x15f7dc us _ZN3swg15MovieController9GotoLabelEPKNS_6RecordE
   WHAT IT DOES: the movie action "go to label and stop": on the innermost loaded sub-movie,
   marks a jump to the frame of the label the record names and stops the clip.
   WAITS: no
   entry: this, the action record (the label id in its first word); exit: nothing */
void MovieController::GotoLabel(const Record *r)
{
    MovieController *c = Leaf();
    c->jumped = 1;
    c->frame = c->FindFrame(r->w[0]);
    c->Stop();
}

/* @implements 0x15f82c us _ZN3swg15MovieController9GetMatrixEPKNS_6RecordE
   WHAT IT DOES: the matrix a reference record stands for.
   HOW: the record's first word (its kind) picks a member function from the matrix table
   (g_matrixKinds), which is called with the record.
   WAITS: no
   entry: this, the reference record; exit: the matrix */
const Matrix *MovieController::GetMatrix(const Record *r)
{
    int kind = r->w[0];
    return (this->*g_matrixKinds[kind])(r);
}

/* @implements 0x15f89c us _ZN3swg15MovieController11MatrixByRefEPKNS_6RecordE
   WHAT IT DOES: matrix reference kind: the record points at another reference record (its
   third word is an offset into the movie data); the matrix is that one's. */
const Matrix *MovieController::MatrixByRef(const Record *r)
{
    return GetMatrix((const Record *)(data.file->base + r->w[2]));
}

/* @implements 0x15f8c4 us _ZN3swg15MovieController12MatrixByRefBEPKNS_6RecordE
   WHAT IT DOES: matrix reference kind 1: the same as kind 0 (MatrixByRef). */
const Matrix *MovieController::MatrixByRefB(const Record *r)
{
    return GetMatrix((const Record *)(data.file->base + r->w[2]));
}

/* @implements 0x15f8ec us _ZN3swg15MovieController13MatrixAtWord3EPKNS_6RecordE
   WHAT IT DOES: matrix reference kind: the matrix whose index is the record's fourth word. */
const Matrix *MovieController::MatrixAtWord3(const Record *r)
{
    return data.file->matrices + r->w[3];
}

/* @implements 0x15f904 us _ZN3swg15MovieController13MatrixAtWord2EPKNS_6RecordE
   WHAT IT DOES: matrix reference kind: the matrix whose index is the record's third word. */
const Matrix *MovieController::MatrixAtWord2(const Record *r)
{
    return data.file->matrices + r->w[2];
}

/* @implements 0x15f91c us _ZN3swg15MovieController13MatrixAtWord5EPKNS_6RecordE
   WHAT IT DOES: matrix reference kind: the matrix whose index is the record's sixth word. */
const Matrix *MovieController::MatrixAtWord5(const Record *r)
{
    return data.file->matrices + r->w[5];
}

/* @implements 0x15f934 us _ZN3swg15MovieController14MatrixAtWord5BEPKNS_6RecordE
   WHAT IT DOES: matrix reference kind 5: the same as kind 4 (MatrixAtWord5). */
const Matrix *MovieController::MatrixAtWord5B(const Record *r)
{
    return data.file->matrices + r->w[5];
}

/* @implements 0x15f94c us _ZN3swg15MovieController9GetCxformEPKNS_6RecordE
   WHAT IT DOES: the colour transform a reference record stands for.
   HOW: the record's first word picks a member function from the colour-transform table
   (g_cxformKinds), which is called with the record.
   WAITS: no
   entry: this, the reference record; exit: the colour transform */
const Cxform *MovieController::GetCxform(const Record *r)
{
    int kind = r->w[0];
    return (this->*g_cxformKinds[kind])(r);
}

/* @implements 0x15f9bc us _ZN3swg15MovieController16CxformByRefWord3EPKNS_6RecordE
   WHAT IT DOES: colour-transform reference kind: the record's fourth word is an offset to
   another reference record; the colour transform is that one's. */
const Cxform *MovieController::CxformByRefWord3(const Record *r)
{
    return GetCxform((const Record *)(data.file->base + r->w[3]));
}

/* @implements 0x15f9e4 us _ZN3swg15MovieController13CxformAtWord3EPKNS_6RecordE
   WHAT IT DOES: colour-transform reference kind: the colour transform whose index is the
   record's fourth word. */
const Cxform *MovieController::CxformAtWord3(const Record *r)
{
    return data.file->cxforms + r->w[3];
}

/* @implements 0x15f9fc us _ZN3swg15MovieController16CxformByRefWord2EPKNS_6RecordE
   WHAT IT DOES: colour-transform reference kind: the record's third word is an offset to
   another reference record; the colour transform is that one's. */
const Cxform *MovieController::CxformByRefWord2(const Record *r)
{
    return GetCxform((const Record *)(data.file->base + r->w[2]));
}

/* @implements 0x15fa24 us _ZN3swg15MovieController14CxformAtWord3BEPKNS_6RecordE
   WHAT IT DOES: colour-transform reference kind 3: the same as kind 1 (CxformAtWord3). */
const Cxform *MovieController::CxformAtWord3B(const Record *r)
{
    return data.file->cxforms + r->w[3];
}

/* @implements 0x15fa3c us _ZN3swg15MovieController13CxformDefaultEPKNS_6RecordE
   WHAT IT DOES: colour-transform reference kind: the default (identity) colour transform. */
const Cxform *MovieController::CxformDefault(const Record *)
{
    return &g_movieIdentityCxform;
}

/* @implements 0x15fa48 us _ZN3swg15MovieController13CxformAtWord6EPKNS_6RecordE
   WHAT IT DOES: colour-transform reference kind: the colour transform whose index is the
   record's seventh word. */
const Cxform *MovieController::CxformAtWord6(const Record *r)
{
    return data.file->cxforms + r->w[6];
}

/* @implements 0x15fa60 us _ZN3swg15MovieController5CloneEPS0_
   WHAT IT DOES: makes a copy of the clip under another parent: the host builds a new
   controller from the same movie data, which is told what placed this one and gets this
   clip's five script slots.
   HOW: the slot counter is set before the host is called.
   WAITS: no
   entry: this, the parent for the copy; exit: the new controller */
MovieController *MovieController::Clone(MovieController *parent)
{
    int i = 0;
    MovieController *c = host->CreateChild(parent, data.file, (char *)data.header, -1, 1);
    const int *slot = slots;
    c->placedAt = placedAt;
    c->placedBy = placedBy;
    for (; i < 5; i++, slot++)
        c->SetSlot(i, *slot);
    return c;
}

/* The data of one of the movie's nested movie definitions: the table of definitions gives the
   command, the command where its data is. */
static inline char *smc01Definition(const MovieFile *file, int i)
{
    const int *ref = file->refs + i;
    const CommandEntry *command = file->commands + *ref;
    return file->base + command->offset;
}

/* @implements 0x15faf0 us _ZN3swg15MovieController12CreateNestedEi
   WHAT IT DOES: builds a clip from one of the movie data's nested movie definitions: the
   data's table of definitions gives the command, whose data is the new clip's header.
   HOW: the host makes the clip, with this one as its parent and no id.
   WAITS: no
   entry: this, the definition's index; exit: the new controller */
MovieController *MovieController::CreateNested(int i)
{
    return host->CreateChild(this, data.file, smc01Definition(data.file, i), -1, 1);
}

/* @implements 0x15fb50 us _ZN3swg15MovieController7ReleaseEb
   WHAT IT DOES: takes the clip down: at once through the host, or (when asked to defer) by
   flagging it for the host to take down later.
   WAITS: no
   entry: this, defer; exit: nothing */
void MovieController::Release(bool defer)
{
    if (defer)
        dying = 1;
    else
        host->Release(this);
}

/* @implements 0x15fb94 us _ZN3swg15MovieController9LoadMovieEi
   WHAT IT DOES: loads a movie into the clip as its sub-movie, taking down the one it had; the
   new one takes the owner's flag at +280.
   HOW: the owner's loader unloads and loads.
   WAITS: no
   entry: this, the movie's name id; exit: nothing */
void MovieController::LoadMovie(int name)
{
    Loader *ld = owner->loader;
    if (ld) {
        if (child)
            ld->Unload(child);
        child = owner->loader->Load(name);
        child->modesEnabled = owner->modesEnabled;
    }
}

}
