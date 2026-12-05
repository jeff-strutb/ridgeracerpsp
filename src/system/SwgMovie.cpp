/* The swg Flash-player movie object file (retail 0x15af2c to 0x15d99c).
   A swg::Movie owns a Renderer and several controller objects (set through its setters), a
   data block at +8 (movie file header, the entry table at +64) and the command queue: each
   queued call is a MovieCommand (SwgMovieCommand.cpp) holding a pointer to one of the
   MovieController member functions below. The functions are in address order. */

extern "C" float cosf(float);
extern "C" float sinf(float);

namespace swg {

struct Cxform {
    float m[8];
};
struct Matrix {
    float a, b, m2, depth, c, d, m6, m7, m8, m9, m10, m11, tx, ty, m14, m15;
};

/* The 2D transform of a display object: matrix, colour transform, rotation angle (degrees)
   and the visible flag. */
struct Transform {
    Matrix matrix;
    Cxform cxform;
    float angle;
    int id;          /* the display object's id (MovieController::id, compared by FindChild) */
    char pad[3];
    char visible;

    void Translate(float x, float y)
    {
        matrix.tx += x;
        matrix.ty += y;
    }
    void SetScale(float x, float y)
    {
        matrix.a = x;
        matrix.d = y;
    }
    void Scale(float x, float y) { SetScale(matrix.a * x, matrix.d * y); }
    void SetCxform(const Cxform &c) { cxform = c; }
    void Rotate(float degrees)
    {
        angle = degrees;
        float r = degrees * 3.14159274f / 180.0f;
        float c = cosf(r);
        float s = sinf(r);
        matrix.a = c;
        matrix.c = -s;
        matrix.b = s;
        matrix.d = c;
    }
};


struct Movie;
struct MovieData;
struct Obj96 {
    char pad[96];
    int m96;
};
struct Item244;
struct Item252 {
    char pad[24];
    int m24;
    char pad28[8];
    int m36;
    int m40;
    void SetRange(int a, int b)
    {
        m36 = a;
        m40 = b;
    }
};

/* The renderer; the slots used here are named by what the callers pass. */
struct Renderer {
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4(Movie *, MovieData *);
    virtual int v5(int, MovieData *, char *, void *, int);
    virtual void v6(int);
    virtual void v7();
    virtual Item252 *v8(...);
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void *v12();
};

/* The two attached controller objects at +224 and +228: slot 2 attaches them to the movie. */
struct Hook {
    virtual void v0();
    virtual void v1();
    virtual void Attach(Movie *);
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
};

struct SoundController {
    virtual void v0();
    virtual void v1();
    virtual void Attach(Movie *);
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
};

struct Entry {
    int type;
    int offset;
};

/* An input event: a type, then a bit index (types 5 and 6) or two floats (type 1). */
enum EventType { EvNone = 0, EvPoint = 1, EvDown = 5, EvUp = 6 };
struct Event {
    EventType type;
    union {
        float f;
        signed char bit;
    } a;
    float g;
};

enum Mode { Mode0, Mode1, Mode2 };

struct Item244 {
    char pad[164];
    int m164;
    char pad168[140];
    Mode m308;
};

/* A growable array as the movie file reader keeps them: begin, end, capacity. Its destructor only
   walks the (trivially destroyed) elements. */
template <class T>
inline void destroy(T *first, T *last)
{
    for (; first != last; ++first) {
    }
}
template <class T>
struct Vec {
    T *b, *e, *c;
    Vec() : b(0), e(0), c(0) {}
    T *begin() { return b; }
    T *end() { return e; }
    ~Vec()
    {
        T *last = e;
        destroy(b, last);
    }
};
struct E12 {
    int a[3];
};
struct E32 {
    int a[8];
};
struct E40 {
    int a[10];
};
struct E64 {
    int a[16];
};
struct MovieHeader {
    char pad[40];
    unsigned flags40;
    int m44;
    char pad48[144];
    int m192;
};

/* The movie file data: the file base and header, ten tables and eight lists of words. */
struct MovieData {
    char *base;
    MovieHeader *header;
    Vec<E64> t8;
    Vec<E32> t20;
    Vec<E12> t32;
    Vec<E40> t44;
    Vec<Entry> entries;
    Vec<E12> t68;
    Vec<int> w80, w92, w104;
    Vec<int> lists[8];
    MovieData();
    int Word92(int i)
    {
        int *p = w92.b + i;
        return *p;
    }
    const char *StringOf(int k, int i)
    {
        const char *s = "";
        if (i >= 0 && i < lists[k].e - lists[k].b)
            s = base + lists[k].b[i];
        return s;
    }
};

}

struct Replay;
extern "C" void f_161fbc(Replay *);
extern "C" void f_161ff8(Replay *);
void f_15a754(void *);
int f_15e1f0(void *, const swg::Event *);
void f_15ff90(swg::Item252 *, const swg::Event *);
void f_15a7b0(void *, void *);
void f_160a88(void *);
void f_15fe18(void *);
void *f_161e94(void *, void *, int, int, int, int);
namespace swg {
struct MovieController;
}
void *f_15ab74(void *, int, const char *);
int f_15e0f4(int);

namespace swg {


/* The display object a movie command targets: a 4x4 matrix at +64, a colour transform at +128,
   the rotation angle in degrees at +160 and a visible flag at +171. Its member functions are
   called through the queued commands (pointers to these members). */
struct MovieController {
    char pad0[64];
    Transform xf;

    MovieController *FindChild(int id, bool deep);
    void SetVisible(const bool &v);
    void Translate(const float &dx, const float &dy);
    void Rotate(const float &degrees);
    void Scale(const float &sx, const float &sy);
    void SetScale(const float &sx, const float &sy);
    void SetMatrix(const Matrix &m);
    void SetAlpha(const float &a);
    void SetCxform(const Cxform &c);
    void Update(const Matrix *parent);
    /* members defined in the next object file (the commands queued below point at them) */
    void SetPosition(const float &, const float &);
    void Stop();
    void Play();
    void GotoFrame(const int &);
    void NextFrame();
    void PrevFrame();
    void GotoLabel(const int &);
};

struct Movie {
    bool flag0, flag1, flag2;
    float m4;
    MovieData data;
    Renderer *renderer;
    Hook *hook224;
    Hook *hook228;
    int m232;
    SoundController *sound;
    int pad240;
    unsigned item244;
    void *item248;
    Item252 *item252;
    int range256;
    int m260;
    float m264;
    unsigned char m268;
    char pad269[3];
    int range272;
    int m276;
    char m280;
    char pad281[3];
    int m284;
    float m288, m292;
    int bits[8];
    signed char m328;

    Movie(Renderer *r, void *file, Hook *h224, Hook *h228, int v232, SoundController *snd, int v260, unsigned char v268);
    ~Movie();
    void f_15b950(void *file);
    void f_15ba88();
    void f_15bbac(const Event *e);
    void f_15bd20(float dt);
    void f_15bee8(Mode v);
    int f_15c0f0(int i);
    const char *f_15c098(int k, int i);
    void f_15c2a4(Obj96 *a, Obj96 *b, int c);
    void SetRenderer(Renderer *r);
    void f_15b934();
    void f_15b9bc(Hook *h);
    void f_15b9f8(Hook *h);
    void f_15ba34(int v);
    void SetSound(SoundController *s);
    void f_15ba78(int v);
    void f_15ba80(unsigned char v);
    MovieController *FindController(int id);
    void f_15c014();
    void f_15c03c();
    int f_15c064();
    void *f_15c07c(int k, const char *name);
    void f_15c104();
    void f_15c13c();
    void f_15c174();
    void f_15c19c();
    void SetRange(int a, int b);
    bool TestBit(signed char i);
    template <class A, class B>
    bool ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const A &, const B &), const A &a, const B &b);
    template <class A>
    bool ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const A &), const A &a);
    bool ApplyAndQueue(int id, bool imm, void (MovieController::*fn)());
    bool ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const Matrix &), const Matrix &m);
    bool ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const Cxform &), const Cxform &c);
    bool ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const int &), const int &v);
    bool ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const bool &), const bool &v);

    bool QueueTranslate(int id, float x, float y, bool imm);
    bool QueueSetPosition(int id, float x, float y, bool imm);
    bool QueueRotate(int id, float degrees, bool imm);
    bool QueueScale(int id, float x, float y, bool imm);
    bool QueueSetScale(int id, float x, float y, bool imm);
    bool QueueSetMatrix(int id, const Matrix &m, bool imm);
    bool QueueSetAlpha(int id, float a, bool imm);
    bool QueueSetCxform(int id, const Cxform &c, bool imm);
    bool QueueStop(int id, bool imm);
    bool QueuePlay(int id, bool imm);
    bool QueueGotoFrame(int id, int v, bool imm);
    bool QueueNextFrame(int id, bool imm);
    bool QueuePrevFrame(int id, bool imm);
    bool QueueGotoLabel(int id, int v, bool imm);
    bool QueueSetVisible(int id, bool v, bool imm);
    void f_15c200();
    void *f_15c35c(int a, int b, int c, int d);
    char *EntryOfType0(int i);
    char *EntryOfType1(int i);
    char *EntryOfType2(int i);
    char *EntryOfType3(int i);
    char *EntryOfType4(int i);
    char *EntryOfType5(int i);
};

/* @draft 0x15d318 us _ZN3swg9MovieDataC1Ev
   WHAT IT DOES: Clears the movie file data: file base, header, ten empty tables and eight empty word lists.
   HOW: each table is three zero pointers (begin, end, capacity); the eight lists are a counted loop.
   WAITS: no
   entry: a0 the data; exit: none */
MovieData::MovieData() : base(0), header(0) {}

/* @draft 0x15af2c us _ZN3swg5MovieC2EPNS_8RendererEPvPNS_4HookES5_iPNS_15SoundControllerEih
   WHAT IT DOES: Constructs a movie: clears the file data, the renderer, the +244 and +252 objects
   and sets its flags, then installs the renderer, both hooks, the word at +232, the sound
   controller, loads the movie file and sets the word at +260 and the byte at +268.
   HOW: calls the setters in order; a throw from any of them destroys the file data.
   WAITS: no
   entry: a0 this, a1 renderer, a2 file, a3 hook, t0 hook, t1 +232 value, t2 sound controller,
   t3 +260 value, 64(sp) +268 byte; exit: none */
Movie::Movie(Renderer *r, void *file, Hook *h224, Hook *h228, int v232, SoundController *snd, int v260, unsigned char v268)
{
    flag2 = 1;
    flag0 = 0;
    flag1 = 0;
    renderer = 0;
    item244 = 0;
    SetRenderer(r);
    item252 = 0;
    f_15b9bc(h224);
    f_15b9f8(h228);
    f_15ba34(v232);
    SetSound(snd);
    f_15b950(file);
    f_15ba78(v260);
    f_15ba80(v268);
}

/* @draft 0x15b170 us _ZN3swg5MovieC1EPNS_8RendererEPvPNS_4HookES5_iPNS_15SoundControllerEih
   WHAT IT DOES: The complete-object constructor of Movie: the same source as the base-object
   constructor above (no virtual bases), compiled as a second copy; it differs from 0x15af2c only in
   its jump targets.
   HOW: as _ZN3swg5MovieC2EPNS_8RendererEPvPNS_4HookES5_iPNS_15SoundControllerEih.
   WAITS: no
   entry: as above; exit: none */

/* @implements 0x15b3b4 us _ZN3swg5MovieD2Ev
   WHAT IT DOES: Destroys a movie: when it has a +244 object, calls the renderer's slot 6; then
   the file data goes away.
   HOW: one virtual call, then the inline destruction of the file data tables.
   WAITS: no
   entry: a0 this; exit: none */
Movie::~Movie()
{
    if (item244)
        renderer->v6(item244);
}

/* @implements 0x15b670 us _ZN3swg5MovieD1Ev
   WHAT IT DOES: The complete-object destructor of Movie: identical to the base-object destructor above
   (the class has no virtual bases), compiled as a second copy of the same source.
   HOW: as _ZN3swg5MovieD2Ev.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15b950 us _ZN3swg5Movie8f_15b950EPv
   WHAT IT DOES: Loads the movie file into the file data and reads its header flag: bit 1 of the
   header word at +40 goes to the byte at +280; then calls the sound controller's slot 3.
   HOW: f_15a7b0 on the data, bit test, virtual call when there is a sound controller.
   WAITS: no
   entry: a0 this, a1 file; exit: none */
void Movie::f_15b950(void *file)
{
    MovieData *d = &data;
    f_15a7b0(d, file);
    m280 = (d->header->flags40 >> 1) & 1;
    if (sound)
        sound->v3();
}

/* @draft 0x15ba88 us _ZN3swg5Movie8f_15ba88Ev
   WHAT IT DOES: Restarts the movie: converts the word at +260 to the float at +264, clears the bit
   set at +296 and the byte at +328, drops the +252 object, has the renderer set up the file data
   and build the +244 object from the entry the header names, and tells the sound controller.
   HOW: renderer slots 6, 4 and 5, f_15c07c for the root name.
   WAITS: no
   entry: a0 this; exit: none
   Remaining difference (15 of 73 words): retail stores the result of f_15c07c (+248) before loading the
   arguments of the next renderer call (the file data pointers); here those loads are issued first. The
   flag at +328 is a signed char now (f_15bbac stores the raw bit index there and its reload of the event type
   after that store needs a char store); as a bool the nine clearing stores came in retail's order (15 words),
   as a char sched1 issues the byte store first (it has dependants in the later blocks: alias set 0
   against the loads through the file data pointer), 24 words. */
void Movie::f_15ba88()
{
    int p = item244;
    m264 = (float)m260;
    bits[0] = 0;
    bits[1] = 0;
    bits[2] = 0;
    bits[3] = 0;
    bits[4] = 0;
    bits[5] = 0;
    bits[6] = 0;
    bits[7] = 0;
    m328 = 0;
    m4 = 0;
    item252 = 0;
    if (p)
        renderer->v6(p);
    MovieData *d = &data;
    renderer->v4(this, d);
    item248 = f_15c07c(3, "_root");
    item244 = renderer->v5(0, d, d->base + d->entries.b[d->header->m192].offset, item248, 0);
    if (sound)
        sound->v4();
}

/* @implements 0x15bbac us _ZN3swg5Movie8f_15bbacEPKNS_5EventE
   WHAT IT DOES: Takes an input event while the movie runs: type 1 stores two floats (+288, +292),
   type 5 sets and type 6 clears a bit of the word array at +296 (type 5 also remembers the
   bit index at +328); then types 5 and 6 are passed to the +244 object and to the replayer the
   renderer provides, and any other type goes to the +252 object when it belongs to the current range.
   HOW: two switches on the type; the second reads the event again. The type is an enum, so an
   int store (the bit word) does not make the second read reload it, while the byte store of the
   bit index (a char, alias set 0) does (type 5 reloads it, type 6 does not).
   WAITS: no
   entry: a0 this, a1 event; exit: none */
void Movie::f_15bbac(const Event *e)
{
    if (flag0)
        return;
    if (!flag2)
        return;
    switch (e->type) {
    case 1:
        m288 = e->a.f;
        m292 = e->g;
        break;
    case 5: {
        signed char b = e->a.bit;
        m328 = b;
        bits[b >> 5] |= 1 << (b & 31);
        break;
    }
    case 6: {
        signed char b = e->a.bit;
        bits[b >> 5] &= ~(1 << (b & 31));
        break;
    }
    }
    switch (e->type) {
    case 5:
        f_15e1f0((void *)item244, e);
        f_161ff8((Replay *)renderer->v12());
        break;
    case 6:
        f_15e1f0((void *)item244, e);
        f_161fbc((Replay *)renderer->v12());
        break;
    default:
        if (item252 && item252->m24 == range256)
            f_15ff90(item252, e);
        break;
    }
}

/* The default (identity) transform handed to a clip's Update: matrix, colour transform, zero tail. */
extern Matrix D_1d82b8;
extern Cxform D_1d82f8;
struct Identity {
    Matrix matrix;
    Cxform cxform;
    float m96;
    Identity()
    {
        matrix = D_1d82b8;
        cxform = D_1d82f8;
        m96 = 0;
    }
};

/* @implements 0x15bd20 us _ZN3swg5Movie8f_15bd20Ef
   WHAT IT DOES: Advances the running movie by dt: adds dt to the clock at +4, tells the sound controller (slot 5), then
   for every whole frame stored in +264 (the frame length in +260) clears the range, takes one frame
   off, updates the root clip with the identity transform and refreshes the +252 object; the
   remainder is topped up with the file's frame rate times dt and the +244 object is told.
   HOW: float loop with the frame-length compare at the bottom; Update is MovieController::Update.
   WAITS: no
   entry: a0 this, f12 dt; exit: none */
void Movie::f_15bd20(float dt)
{
    if (flag1)
        return;
    if (flag0)
        return;
    m4 += dt;
    if (sound)
        sound->v5();
    while ((float)m260 <= m264) {
        SetRange(-1, 0);
        m264 -= (float)m260;
        Identity t;
        ((MovieController *)item244)->Update(&t.matrix);
        f_15c200();
    }
    if (sound)
        sound->v6();
    m264 += (float)data.header->m44 * dt;
}

/* @implements 0x15bee8 us _ZN3swg5Movie8f_15bee8ENS_4ModeE
   WHAT IT DOES: Sets the mode at +284 and the +244 object's word at +308, then runs the hook's
   slots for the mode.
   HOW: hook slot 3 first, hook slot 11 last, slots 5, 6, 7 or 7 between for mode 1 or 2.
   WAITS: no
   entry: a0 this, a1 mode; exit: none */
void Movie::f_15bee8(Mode v)
{
    if (flag0 == 0 && hook224) {
        hook224->v3();
        m284 = v;
        ((Item244 *)item244)->m308 = v;
        f_160a88((void *)item244);
        if (v == 0) {
            if (m284 == 1) {
                hook224->v5();
                hook224->v6();
                hook224->v7();
            } else if (m284 == 2) {
                hook224->v7();
            }
        }
        hook224->v11();
    }
}

/* @implements 0x15c0f0 us _ZN3swg5Movie8f_15c0f0Ei
   WHAT IT DOES: Returns word i of the file data's word list at +92 (data +100).
   HOW: one indexed load.
   WAITS: no
   entry: a0 this, a1 index; exit: v0 the word */
int Movie::f_15c0f0(int i)
{
    return data.Word92(i);
}

/* @draft 0x15c098 us _ZN3swg5Movie8f_15c098Eii
   WHAT IT DOES: Returns the string at index i of list k in the file data, or "" when the index is out of range.
   HOW: list k is one of the eight lists at data +116; the entry is an offset from the file base.
   WAITS: no
   entry: a0 this, a1 list, a2 index; exit: v0 string */
const char *Movie::f_15c098(int k, int i)
{
    return data.StringOf(k, i);
}

/* @implements 0x15c2a4 us _ZN3swg5Movie8f_15c2a4EPNS_5Obj96ES2_i
   WHAT IT DOES: Sets the mode of the first object from the second's (or the default) and, when it
   changed against the stored mode, calls the hook's slots for it.
   HOW: switch on the mode: 0 slot 7, 1 slot 4, 2 slots 5 and 6.
   WAITS: no
   entry: a0 this, a1 first, a2 second, a3 default; exit: none */
void Movie::f_15c2a4(Obj96 *a, Obj96 *b, int c)
{
    if (hook224) {
        int m = b->m96;
        if (m == 0)
            a->m96 = c;
        else
            a->m96 = m;
        int s = a->m96;
        if (s != m284) {
            switch (s) {
            case 0:
                hook224->v7();
                break;
            case 1:
                hook224->v4();
                break;
            case 2:
                hook224->v5();
                hook224->v6();
                break;
            }
            m284 = a->m96;
        }
    }
}

/* @implements 0x15b92c us _ZN3swg5Movie11SetRendererEPNS_8RendererE
   WHAT IT DOES: Sets the movie's renderer.
   HOW: one store at +220.
   WAITS: no
   entry: a0 this, a1 renderer; exit: none */
void Movie::SetRenderer(Renderer *r)
{
    renderer = r;
}

/* @implements 0x15b934 us _ZN3swg5Movie8f_15b934Ev
   WHAT IT DOES: Calls f_15a754 on the movie.
   HOW: passes this through.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::f_15b934()
{
    f_15a754(this);
}

/* @implements 0x15b9bc us _ZN3swg5Movie8f_15b9bcEPNS_4HookE
   WHAT IT DOES: Sets the controller object at +224 and, when there is one, attaches it to this
   movie (its virtual slot 2).
   HOW: store, null check, virtual call.
   WAITS: no
   entry: a0 this, a1 controller; exit: none */
void Movie::f_15b9bc(Hook *h)
{
    hook224 = h;
    if (h)
        h->Attach(this);
}

/* @implements 0x15b9f8 us _ZN3swg5Movie8f_15b9f8EPNS_4HookE
   WHAT IT DOES: Sets the controller object at +228 and attaches it to this movie.
   HOW: as f_15b9bc.
   WAITS: no
   entry: a0 this, a1 controller; exit: none */
void Movie::f_15b9f8(Hook *h)
{
    hook228 = h;
    if (h)
        h->Attach(this);
}

/* @implements 0x15ba34 us _ZN3swg5Movie8f_15ba34Ei
   WHAT IT DOES: Sets the word at +232.
   HOW: one store.
   WAITS: no
   entry: a0 this, a1 value; exit: none */
void Movie::f_15ba34(int v)
{
    m232 = v;
}

/* @implements 0x15ba3c us _ZN3swg5Movie8SetSoundEPNS_15SoundControllerE
   WHAT IT DOES: Sets the sound controller at +236 and attaches it to this movie.
   HOW: as f_15b9bc.
   WAITS: no
   entry: a0 this, a1 controller; exit: none */
void Movie::SetSound(SoundController *s)
{
    sound = s;
    if (s)
        s->Attach(this);
}

/* @implements 0x15ba78 us _ZN3swg5Movie8f_15ba78Ei
   WHAT IT DOES: Sets the word at +260.
   HOW: one store.
   WAITS: no
   entry: a0 this, a1 value; exit: none */
void Movie::f_15ba78(int v)
{
    m260 = v;
}

/* @implements 0x15ba80 us _ZN3swg5Movie8f_15ba80Eh
   WHAT IT DOES: Sets the byte at +268.
   HOW: one store.
   WAITS: no
   entry: a0 this, a1 value; exit: none */
void Movie::f_15ba80(unsigned char v)
{
    m268 = v;
}

/* @implements 0x15bfe4 us _ZN3swg5Movie14FindControllerEi
   WHAT IT DOES: Finds the display object (clip controller) with the given id: the movie's root
   clip at +244 when it has that id, otherwise the first clip with it anywhere below the root.
   HOW: compares the root's id, then MovieController::FindChild(id, deep).
   WAITS: no
   entry: a0 this, a1 id; exit: v0 the controller, or 0 */
MovieController *Movie::FindController(int id)
{
    MovieController *p = (MovieController *)item244;
    if (p->xf.id == id)
        return p;
    return p->FindChild(id, true);
}

/* @implements 0x15c014 us _ZN3swg5Movie8f_15c014Ev
   WHAT IT DOES: Calls the renderer's virtual slot 7.
   HOW: virtual call on the renderer at +220.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::f_15c014()
{
    renderer->v7();
}

/* @implements 0x15c03c us _ZN3swg5Movie8f_15c03cEv
   WHAT IT DOES: Calls the renderer's virtual slot 8.
   HOW: virtual call on the renderer at +220.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::f_15c03c()
{
    renderer->v8();
}

/* @implements 0x15c064 us _ZN3swg5Movie8f_15c064Ev
   WHAT IT DOES: Returns the word at +24 of the object at +252, or -1 when there is none.
   HOW: null check.
   WAITS: no
   entry: a0 this; exit: v0 value */
int Movie::f_15c064()
{
    return item252 ? item252->m24 : -1;
}

/* @implements 0x15c07c us _ZN3swg5Movie8f_15c07cEi
   WHAT IT DOES: Calls f_15ab74 on the data block at +8, passing the selector through.
   HOW: this + 8, tail value returned.
   WAITS: no
   entry: a0 this, a1 selector; exit: v0 result */
void *Movie::f_15c07c(int k, const char *name)
{
    return f_15ab74(&data, k, name);
}

/* @implements 0x15c104 us _ZN3swg5Movie8f_15c104Ev
   WHAT IT DOES: Calls the sound controller's virtual slot 7, if there is one.
   HOW: null check, virtual call.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::f_15c104()
{
    if (sound)
        sound->v7();
}

/* @implements 0x15c13c us _ZN3swg5Movie8f_15c13cEv
   WHAT IT DOES: Calls the sound controller's virtual slot 8, if there is one.
   HOW: null check, virtual call.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::f_15c13c()
{
    if (sound)
        sound->v8();
}

/* @implements 0x15c174 us _ZN3swg5Movie8f_15c174Ev
   WHAT IT DOES: Calls the renderer's virtual slot 10.
   HOW: virtual call on the renderer at +220.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::f_15c174()
{
    renderer->v10();
}

/* @implements 0x15c19c us _ZN3swg5Movie8f_15c19cEv
   WHAT IT DOES: Calls the renderer's virtual slot 11.
   HOW: virtual call on the renderer at +220.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::f_15c19c()
{
    renderer->v11();
}

/* @implements 0x15c1c4 us _ZN3swg5Movie8SetRangeEii
   WHAT IT DOES: Stores a range start (+256) and, unless it is -1, the range end (+272) and
   f_15e0f4 of it (+276).
   HOW: stores, one call.
   WAITS: no
   entry: a0 this, a1 start, a2 end; exit: none */
void Movie::SetRange(int a, int b)
{
    range256 = a;
    if (a != -1) {
        range272 = b;
        m276 = f_15e0f4(b);
    }
}

/* @implements 0x15c200 us _ZN3swg5Movie8f_15c200Ev
   WHAT IT DOES: Refreshes the object at +252 from the stored range: with no range the object is
   cleared; otherwise the renderer provides one for the range start, it receives the range end
   and its derived value, and when it is a new object it is stored and f_15fe18 is run on it.
   HOW: renderer virtual slot 8, then the two range words are passed to a setter, so both are loaded before either
   is stored (the stored int and the loaded int would otherwise be ordered), compare with the old object.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::f_15c200()
{
    if (range256 == -1) {
        item252 = 0;
        return;
    }
    Item252 *n = renderer->v8(range256);
    n->SetRange(range272, m276);
    if (n != item252) {
        item252 = n;
        f_15fe18(n);
    }
}

/* @implements 0x15c278 us _ZN3swg5Movie7TestBitEa
   WHAT IT DOES: Tests bit i (a signed byte) of the 32-bit word array at +296.
   HOW: word i >> 5, mask 1 << (i & 31).
   WAITS: no
   entry: a0 this, a1 bit index; exit: v0 0 or 1 */
bool Movie::TestBit(signed char i)
{
    unsigned w = bits[i >> 5];
    unsigned m = 1 << (i & 31);
    return (w & m) != 0;
}

/* @implements 0x15c35c us _ZN3swg5Movie8f_15c35cEiiii
   WHAT IT DOES: Asks the renderer for an object from three values, then builds the movie-side
   object from it with the movie's +244 object and the four values.
   HOW: virtual slot 12 of the renderer, then f_161e94.
   WAITS: no
   entry: a0 this, a1..a3 and t0 values; exit: v0 the built object */
void *Movie::f_15c35c(int a, int b, int c, int d)
{
    void *r = renderer->v12();
    return f_161e94(r, (void *)item244, a, b, c, d);
}

/* @implements 0x15c3d8 us _ZN3swg5Movie12EntryOfType0Ei
   WHAT IT DOES: Returns the address in the movie data of entry i of the entry table when the
   entry's type is 0, else 0.
   HOW: entries[i] is {type, offset}; the address is base + offset.
   WAITS: no
   entry: a0 this, a1 index; exit: v0 address or 0 */
char *Movie::EntryOfType0(int i)
{
    Entry *e = &data.entries.b[i];
    char *p = 0;
    if (e->type == 0) {
        int off = e->offset;
        p = data.base + off;
    }
    return p;
}

/* @implements 0x15c408 us _ZN3swg5Movie12EntryOfType1Ei
   WHAT IT DOES: As EntryOfType0, for entries of type 1.
   HOW: type compare, base + offset.
   WAITS: no
   entry: a0 this, a1 index; exit: v0 address or 0 */
char *Movie::EntryOfType1(int i)
{
    Entry *e = &data.entries.b[i];
    char *p = 0;
    if (e->type == 1) {
        int off = e->offset;
        p = data.base + off;
    }
    return p;
}

/* @implements 0x15c440 us _ZN3swg5Movie12EntryOfType2Ei
   WHAT IT DOES: As EntryOfType0, for entries of type 2.
   HOW: type compare, base + offset.
   WAITS: no
   entry: a0 this, a1 index; exit: v0 address or 0 */
char *Movie::EntryOfType2(int i)
{
    Entry *e = &data.entries.b[i];
    char *p = 0;
    if (e->type == 2) {
        int off = e->offset;
        p = data.base + off;
    }
    return p;
}

/* @implements 0x15c478 us _ZN3swg5Movie12EntryOfType3Ei
   WHAT IT DOES: As EntryOfType0, for entries of type 3.
   HOW: type compare, base + offset.
   WAITS: no
   entry: a0 this, a1 index; exit: v0 address or 0 */
char *Movie::EntryOfType3(int i)
{
    Entry *e = &data.entries.b[i];
    char *p = 0;
    if (e->type == 3) {
        int off = e->offset;
        p = data.base + off;
    }
    return p;
}

/* @implements 0x15c4b0 us _ZN3swg5Movie12EntryOfType4Ei
   WHAT IT DOES: As EntryOfType0, for entries of type 4.
   HOW: type compare, base + offset.
   WAITS: no
   entry: a0 this, a1 index; exit: v0 address or 0 */
char *Movie::EntryOfType4(int i)
{
    Entry *e = &data.entries.b[i];
    char *p = 0;
    if (e->type == 4) {
        int off = e->offset;
        p = data.base + off;
    }
    return p;
}

/* @implements 0x15c4e8 us _ZN3swg5Movie12EntryOfType5Ei
   WHAT IT DOES: As EntryOfType0, for entries of type 5.
   HOW: type compare, base + offset.
   WAITS: no
   entry: a0 this, a1 index; exit: v0 address or 0 */
char *Movie::EntryOfType5(int i)
{
    Entry *e = &data.entries.b[i];
    char *p = 0;
    if (e->type == 5) {
        int off = e->offset;
        p = data.base + off;
    }
    return p;
}

/* @implements 0x15c83c us _ZN3swg5Movie14QueueTranslateEiffb
   WHAT IT DOES: Queues (or runs at once) a Translate of the movie object by (x, y).
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueTranslate(int id, float x, float y, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::Translate, x, y);
}

/* @implements 0x15c870 us _ZN3swg5Movie16QueueSetPositionEiffb
   WHAT IT DOES: Queues MovieController::SetPosition (move the clip to x, y) for the clip with the id.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueSetPosition(int id, float x, float y, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::SetPosition, x, y);
}

/* @implements 0x15ca34 us _ZN3swg5Movie11QueueRotateEifb
   WHAT IT DOES: Queues a Rotate of the movie object by an angle in degrees.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueRotate(int id, float degrees, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::Rotate, degrees);
}

/* @implements 0x15ca60 us _ZN3swg5Movie10QueueScaleEiffb
   WHAT IT DOES: Queues a Scale (multiply the scale) of the movie object by (x, y).
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueScale(int id, float x, float y, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::Scale, x, y);
}

/* @implements 0x15ca94 us _ZN3swg5Movie13QueueSetScaleEiffb
   WHAT IT DOES: Queues a SetScale of the movie object to (x, y).
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueSetScale(int id, float x, float y, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::SetScale, x, y);
}

/* @implements 0x15cc88 us _ZN3swg5Movie14QueueSetMatrixEiRKNS_6MatrixEb
   WHAT IT DOES: Queues a SetMatrix of the movie object.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueSetMatrix(int id, const Matrix &m, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::SetMatrix, m);
}

/* @implements 0x15ccb4 us _ZN3swg5Movie13QueueSetAlphaEifb
   WHAT IT DOES: Queues a SetAlpha of the movie object.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueSetAlpha(int id, float a, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::SetAlpha, a);
}

/* @implements 0x15cea8 us _ZN3swg5Movie14QueueSetCxformEiRKNS_6CxformEb
   WHAT IT DOES: Queues a SetCxform (colour transform) of the movie object.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueSetCxform(int id, const Cxform &c, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::SetCxform, c);
}

/* @implements 0x15ced4 us _ZN3swg5Movie9QueueStopEib
   WHAT IT DOES: Queues MovieController::Stop for the clip with the id.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueStop(int id, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::Stop);
}

/* @implements 0x15cef8 us _ZN3swg5Movie9QueuePlayEib
   WHAT IT DOES: Queues MovieController::Play for the clip with the id.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueuePlay(int id, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::Play);
}

/* @implements 0x15d0ac us _ZN3swg5Movie14QueueGotoFrameEiib
   WHAT IT DOES: Queues MovieController::GotoFrame for the clip with the id.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueGotoFrame(int id, int v, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::GotoFrame, v);
}

/* @implements 0x15d0dc us _ZN3swg5Movie14QueueNextFrameEib
   WHAT IT DOES: Queues MovieController::NextFrame for the clip with the id.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueNextFrame(int id, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::NextFrame);
}

/* @implements 0x15d100 us _ZN3swg5Movie14QueuePrevFrameEib
   WHAT IT DOES: Queues MovieController::PrevFrame for the clip with the id.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueuePrevFrame(int id, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::PrevFrame);
}

/* @implements 0x15d124 us _ZN3swg5Movie14QueueGotoLabelEiib
   WHAT IT DOES: Queues MovieController::GotoLabel for the clip with the id.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueGotoLabel(int id, int v, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::GotoLabel, v);
}

/* @implements 0x15d2e4 us _ZN3swg5Movie15QueueSetVisibleEibb
   WHAT IT DOES: Queues a SetVisible of the movie object.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueSetVisible(int id, bool v, bool imm)
{
    return ApplyAndQueue(id, imm, &MovieController::SetVisible, v);
}

/* @implements 0x15d3dc us _ZN3swg15MovieController10SetVisibleERKb
   WHAT IT DOES: Sets the visible flag (+171).
   HOW: direct field accesses.
   WAITS: no
   entry: a0 this, a1.. arguments by reference; exit: none */
void MovieController::SetVisible(const bool &v)
{
    xf.visible = v;
}

/* @implements 0x15d3e8 us _ZN3swg15MovieController9TranslateERKfS2_
   WHAT IT DOES: Moves the object: adds (dx, dy) to the translation of the matrix.
   HOW: direct field accesses.
   WAITS: no
   entry: a0 this, a1.. arguments by reference; exit: none */
void MovieController::Translate(const float &dx, const float &dy)
{
    xf.Translate(dx, dy);
}

/* @implements 0x15d410 us _ZN3swg15MovieController6RotateERKf
   WHAT IT DOES: Sets the rotation angle (degrees, kept at +160) and the matrix rotation terms from its cosine and sine.
   HOW: direct field accesses.
   WAITS: no
   entry: a0 this, a1.. arguments by reference; exit: none */
void MovieController::Rotate(const float &degrees)
{
    xf.Rotate(degrees);
}

/* @implements 0x15d494 us _ZN3swg15MovieController5ScaleERKfS2_
   WHAT IT DOES: Multiplies the matrix x and y scale terms.
   HOW: both products are computed as the arguments of SetScale, so both matrix words are read before
   either is written (the two stores use different base registers and would otherwise order the second
   load after the first store).
   WAITS: no
   entry: a0 this, a1.. arguments by reference; exit: none */
void MovieController::Scale(const float &sx, const float &sy)
{
    xf.Scale(sx, sy);
}

/* @implements 0x15d4bc us _ZN3swg15MovieController8SetScaleERKfS2_
   WHAT IT DOES: Sets the matrix x and y scale terms.
   HOW: direct field accesses.
   WAITS: no
   entry: a0 this, a1.. arguments by reference; exit: none */
void MovieController::SetScale(const float &sx, const float &sy)
{
    xf.SetScale(sx, sy);
}

/* @implements 0x15d4d0 us _ZN3swg15MovieController9SetMatrixERKNS_6MatrixE
   WHAT IT DOES: Copies a whole 4x4 matrix in.
   HOW: direct field accesses.
   WAITS: no
   entry: a0 this, a1.. arguments by reference; exit: none */
void MovieController::SetMatrix(const Matrix &m)
{
    xf.matrix = m;
}

/* @implements 0x15d510 us _ZN3swg15MovieController8SetAlphaERKf
   WHAT IT DOES: Sets the alpha term (word 3) of the colour transform.
   HOW: direct field accesses.
   WAITS: no
   entry: a0 this, a1.. arguments by reference; exit: none */
void MovieController::SetAlpha(const float &a)
{
    xf.cxform.m[3] = a;
}

/* @implements 0x15d51c us _ZN3swg15MovieController9SetCxformERKNS_6CxformE
   WHAT IT DOES: Copies a whole colour transform in.
   HOW: direct field accesses.
   WAITS: no
   entry: a0 this, a1.. arguments by reference; exit: none */
void MovieController::SetCxform(const Cxform &c)
{
    xf.SetCxform(c);
}

}
