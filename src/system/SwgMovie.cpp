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
    float m[16];
};

/* The 2D transform of a display object: matrix, colour transform, rotation angle (degrees)
   and the visible flag. */
struct Transform {
    Matrix matrix;
    Cxform cxform;
    float angle;
    char pad[7];
    char visible;

    void Translate(float x, float y)
    {
        matrix.m[12] += x;
        matrix.m[13] += y;
    }
    void Scale(float x, float y)
    {
        matrix.m[0] *= x;
        matrix.m[5] *= y;
    }
    void SetScale(float x, float y)
    {
        matrix.m[0] = x;
        matrix.m[5] = y;
    }
    void SetCxform(const Cxform &c) { cxform = c; }
    void Rotate(float degrees)
    {
        angle = degrees;
        float r = degrees * 3.14159274f / 180.0f;
        float c = cosf(r);
        float s = sinf(r);
        matrix.m[0] = c;
        matrix.m[5] = c;
        matrix.m[4] = -s;
        matrix.m[1] = s;
    }
};


struct Movie;
struct Item252 {
    char pad[24];
    int m24;
    char pad28[8];
    int m36;
    int m40;
};

/* The renderer; the slots used here are named by what the callers pass. */
struct Renderer {
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual Item252 *v8(...);
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void *v12(int, int, int, int);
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

struct Item244 {
    char pad[164];
    int m164;
};

}

void f_15a754(void *);
void f_15fe18(void *);
void *f_161e94(void *, void *, int, int, int, int);
void f_15e168(void *, int, int);
void *f_15ab74(void *, int);
int f_15e0f4(int);

namespace swg {


/* The display object a movie command targets: a 4x4 matrix at +64, a colour transform at +128,
   the rotation angle in degrees at +160 and a visible flag at +171. Its member functions are
   called through the queued commands (pointers to these members). */
struct MovieController {
    char pad0[64];
    Transform xf;

    void SetVisible(const bool &v);
    void Translate(const float &dx, const float &dy);
    void Rotate(const float &degrees);
    void Scale(const float &sx, const float &sy);
    void SetScale(const float &sx, const float &sy);
    void SetMatrix(const Matrix &m);
    void SetAlpha(const float &a);
    void SetCxform(const Cxform &c);
    /* members defined in the next object file (the commands queued below point at them) */
    void f_15f1bc(const float &, const float &);
    void f_15f6dc();
    void f_15f6f8();
    void f_15f714(const int &);
    void f_15f754();
    void f_15f798();
    void f_15f7dc(const int &);
};

struct Movie {
    char flag0, flag1, flag2;
    int m4;
    char *base;
    char pad12[52];
    Entry *entries;
    char pad68[152];
    Renderer *renderer;
    Hook *hook224;
    Hook *hook228;
    int m232;
    SoundController *sound;
    int pad240;
    Item244 *item244;
    int m248;
    Item252 *item252;
    int range256;
    int m260;
    float m264;
    char m268;
    char pad269[3];
    int range272;
    int m276;
    char m280;
    char pad281[3];
    int m284;
    int pad288[2];
    int bits[1];

    void SetRenderer(Renderer *r);
    void f_15b934();
    void SetHook224(Hook *h);
    void SetHook228(Hook *h);
    void SetM232(int v);
    void SetSound(SoundController *s);
    void SetM260(int v);
    void SetM268(char v);
    void SetItem244Value(int v);
    void RendererV7();
    void RendererV8();
    int GetItem252Size();
    void *f_15c07c(int k);
    void SoundV7();
    void SoundV8();
    void RendererV10();
    void RendererV11();
    void SetRange(int a, int b, int c);
    bool TestBit(signed char i);
    template <class A, class B>
    bool f_15c698(int id, bool imm, void (MovieController::*fn)(const A &, const B &), const A &a, const B &b);
    template <class A>
    bool f_15c8a4(int id, bool imm, void (MovieController::*fn)(const A &), const A &a);
    bool f_15c520(int id, bool imm, void (MovieController::*fn)());
    bool f_15cac8(int id, bool imm, void (MovieController::*fn)(const Matrix &), const Matrix &m);
    bool f_15cce0(int id, bool imm, void (MovieController::*fn)(const Cxform &), const Cxform &c);
    bool f_15cf1c(int id, bool imm, void (MovieController::*fn)(const int &), const int &v);
    bool f_15d154(int id, bool imm, void (MovieController::*fn)(const bool &), const bool &v);

    bool QueueTranslate(int id, float x, float y, bool imm);
    bool f_15c870(int id, float x, float y, bool imm);
    bool QueueRotate(int id, float degrees, bool imm);
    bool QueueScale(int id, float x, float y, bool imm);
    bool QueueSetScale(int id, float x, float y, bool imm);
    bool QueueSetMatrix(int id, const Matrix &m, bool imm);
    bool QueueSetAlpha(int id, float a, bool imm);
    bool QueueSetCxform(int id, const Cxform &c, bool imm);
    bool f_15ced4(int id, bool imm);
    bool f_15cef8(int id, bool imm);
    bool f_15d0ac(int id, int v, bool imm);
    bool f_15d0dc(int id, bool imm);
    bool f_15d100(int id, bool imm);
    bool f_15d124(int id, int v, bool imm);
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

/* @implements 0x15b9bc us _ZN3swg5Movie10SetHook224EPNS_4HookE
   WHAT IT DOES: Sets the controller object at +224 and, when there is one, attaches it to this
   movie (its virtual slot 2).
   HOW: store, null check, virtual call.
   WAITS: no
   entry: a0 this, a1 controller; exit: none */
void Movie::SetHook224(Hook *h)
{
    hook224 = h;
    if (h)
        h->Attach(this);
}

/* @implements 0x15b9f8 us _ZN3swg5Movie10SetHook228EPNS_4HookE
   WHAT IT DOES: Sets the controller object at +228 and attaches it to this movie.
   HOW: as SetHook224.
   WAITS: no
   entry: a0 this, a1 controller; exit: none */
void Movie::SetHook228(Hook *h)
{
    hook228 = h;
    if (h)
        h->Attach(this);
}

/* @implements 0x15ba34 us _ZN3swg5Movie7SetM232Ei
   WHAT IT DOES: Sets the word at +232.
   HOW: one store.
   WAITS: no
   entry: a0 this, a1 value; exit: none */
void Movie::SetM232(int v)
{
    m232 = v;
}

/* @implements 0x15ba3c us _ZN3swg5Movie8SetSoundEPNS_15SoundControllerE
   WHAT IT DOES: Sets the sound controller at +236 and attaches it to this movie.
   HOW: as SetHook224.
   WAITS: no
   entry: a0 this, a1 controller; exit: none */
void Movie::SetSound(SoundController *s)
{
    sound = s;
    if (s)
        s->Attach(this);
}

/* @implements 0x15ba78 us _ZN3swg5Movie7SetM260Ei
   WHAT IT DOES: Sets the word at +260.
   HOW: one store.
   WAITS: no
   entry: a0 this, a1 value; exit: none */
void Movie::SetM260(int v)
{
    m260 = v;
}

/* @implements 0x15ba80 us _ZN3swg5Movie7SetM268Ec
   WHAT IT DOES: Sets the byte at +268.
   HOW: one store.
   WAITS: no
   entry: a0 this, a1 value; exit: none */
void Movie::SetM268(char v)
{
    m268 = v;
}

/* @draft 0x15bfe4 us _ZN3swg5Movie15SetItem244ValueEi
   (Draft: retail loads the constant 1 into a2 before the lw of +244 and leaves the call's delay
   slot empty; this source puts the li into the delay slot. Cause not found.)
   WHAT IT DOES: Changes the value at +164 of the object at +244 when it differs from the
   requested one.
   HOW: compares, then calls f_15e168(object, value, 1).
   WAITS: no
   entry: a0 this, a1 value; exit: none */
void Movie::SetItem244Value(int v)
{
    Item244 *p = item244;
    if (p->m164 != v)
        f_15e168(p, v, 1);
}

/* @implements 0x15c014 us _ZN3swg5Movie10RendererV7Ev
   WHAT IT DOES: Calls the renderer's virtual slot 7.
   HOW: virtual call on the renderer at +220.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::RendererV7()
{
    renderer->v7();
}

/* @implements 0x15c03c us _ZN3swg5Movie10RendererV8Ev
   WHAT IT DOES: Calls the renderer's virtual slot 8.
   HOW: virtual call on the renderer at +220.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::RendererV8()
{
    renderer->v8();
}

/* @implements 0x15c064 us _ZN3swg5Movie14GetItem252SizeEv
   WHAT IT DOES: Returns the word at +24 of the object at +252, or -1 when there is none.
   HOW: null check.
   WAITS: no
   entry: a0 this; exit: v0 value */
int Movie::GetItem252Size()
{
    return item252 ? item252->m24 : -1;
}

/* @implements 0x15c07c us _ZN3swg5Movie8f_15c07cEi
   WHAT IT DOES: Calls f_15ab74 on the data block at +8, passing the selector through.
   HOW: this + 8, tail value returned.
   WAITS: no
   entry: a0 this, a1 selector; exit: v0 result */
void *Movie::f_15c07c(int k)
{
    return f_15ab74(&base, k);
}

/* @implements 0x15c104 us _ZN3swg5Movie7SoundV7Ev
   WHAT IT DOES: Calls the sound controller's virtual slot 7, if there is one.
   HOW: null check, virtual call.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::SoundV7()
{
    if (sound)
        sound->v7();
}

/* @implements 0x15c13c us _ZN3swg5Movie7SoundV8Ev
   WHAT IT DOES: Calls the sound controller's virtual slot 8, if there is one.
   HOW: null check, virtual call.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::SoundV8()
{
    if (sound)
        sound->v8();
}

/* @implements 0x15c174 us _ZN3swg5Movie11RendererV10Ev
   WHAT IT DOES: Calls the renderer's virtual slot 10.
   HOW: virtual call on the renderer at +220.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::RendererV10()
{
    renderer->v10();
}

/* @implements 0x15c19c us _ZN3swg5Movie11RendererV11Ev
   WHAT IT DOES: Calls the renderer's virtual slot 11.
   HOW: virtual call on the renderer at +220.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::RendererV11()
{
    renderer->v11();
}

/* @implements 0x15c1c4 us _ZN3swg5Movie8SetRangeEiii
   WHAT IT DOES: Stores a range start (+256) and, unless it is -1, the range end (+272) and
   f_15e0f4 of it (+276).
   HOW: stores, one call.
   WAITS: no
   entry: a0 this, a1 start, a2 end; exit: none */
void Movie::SetRange(int a, int b, int c)
{
    range256 = a;
    if (a != -1) {
        range272 = b;
        m276 = f_15e0f4(b);
    }
}

/* @draft 0x15c200 us _ZN3swg5Movie8f_15c200Ev
   WHAT IT DOES: Refreshes the object at +252 from the stored range: with no range the object is
   cleared; otherwise the renderer provides one for the range start, it receives the range end
   and its derived value, and when it is a new object it is stored and f_15fe18 is run on it.
   HOW: renderer virtual slot 8, two stores, compare with the old object.
   (Draft: 7 words differ after the call: retail copies the result to a2 first and loads +276 before +272;
   the store order in the source makes no difference. Cause not found.)
   WAITS: no
   entry: a0 this; exit: none */
void Movie::f_15c200()
{
    if (range256 == -1) {
        item252 = 0;
        return;
    }
    Item252 *n = renderer->v8(range256);
    n->m40 = m276;
    n->m36 = range272;
    if (n != item252) {
        item252 = n;
        f_15fe18(n);
    }
}

/* @draft 0x15c278 us _ZN3swg5Movie7TestBitEa
   (Draft: retail keeps li 1 / sllv / and / sltu; combine here turns the mask test into srlv / andi 1.)
   WHAT IT DOES: Tests bit i (a signed byte) of the 32-bit word array at +296.
   HOW: word i >> 5, mask 1 << (i & 31).
   WAITS: no
   entry: a0 this, a1 bit index; exit: v0 0 or 1 */
bool Movie::TestBit(signed char i)
{
    return (bits[i >> 5] & (1 << (i & 31))) != 0;
}

/* @implements 0x15c35c us _ZN3swg5Movie8f_15c35cEiiii
   WHAT IT DOES: Asks the renderer for an object from three values, then builds the movie-side
   object from it with the movie's +244 object and the four values.
   HOW: virtual slot 12 of the renderer, then f_161e94.
   WAITS: no
   entry: a0 this, a1..a3 and t0 values; exit: v0 the built object */
void *Movie::f_15c35c(int a, int b, int c, int d)
{
    void *r = renderer->v12(a, b, c, d);
    return f_161e94(r, item244, a, b, c, d);
}

/* @implements 0x15c3d8 us _ZN3swg5Movie12EntryOfType0Ei
   WHAT IT DOES: Returns the address in the movie data of entry i of the entry table when the
   entry's type is 0, else 0.
   HOW: entries[i] is {type, offset}; the address is base + offset.
   WAITS: no
   entry: a0 this, a1 index; exit: v0 address or 0 */
char *Movie::EntryOfType0(int i)
{
    Entry *e = &entries[i];
    char *p = 0;
    if (e->type == 0) {
        int off = e->offset;
        p = base + off;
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
    Entry *e = &entries[i];
    char *p = 0;
    if (e->type == 1) {
        int off = e->offset;
        p = base + off;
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
    Entry *e = &entries[i];
    char *p = 0;
    if (e->type == 2) {
        int off = e->offset;
        p = base + off;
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
    Entry *e = &entries[i];
    char *p = 0;
    if (e->type == 3) {
        int off = e->offset;
        p = base + off;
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
    Entry *e = &entries[i];
    char *p = 0;
    if (e->type == 4) {
        int off = e->offset;
        p = base + off;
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
    Entry *e = &entries[i];
    char *p = 0;
    if (e->type == 5) {
        int off = e->offset;
        p = base + off;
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
    return f_15c698(id, imm, &MovieController::Translate, x, y);
}

/* @implements 0x15c870 us _ZN3swg5Movie8f_15c870Eiffb
   WHAT IT DOES: Queues a two-float call of the movie object (a member defined in the next object file).
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::f_15c870(int id, float x, float y, bool imm)
{
    return f_15c698(id, imm, &MovieController::f_15f1bc, x, y);
}

/* @implements 0x15ca34 us _ZN3swg5Movie11QueueRotateEifb
   WHAT IT DOES: Queues a Rotate of the movie object by an angle in degrees.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueRotate(int id, float degrees, bool imm)
{
    return f_15c8a4(id, imm, &MovieController::Rotate, degrees);
}

/* @implements 0x15ca60 us _ZN3swg5Movie10QueueScaleEiffb
   WHAT IT DOES: Queues a Scale (multiply the scale) of the movie object by (x, y).
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueScale(int id, float x, float y, bool imm)
{
    return f_15c698(id, imm, &MovieController::Scale, x, y);
}

/* @implements 0x15ca94 us _ZN3swg5Movie13QueueSetScaleEiffb
   WHAT IT DOES: Queues a SetScale of the movie object to (x, y).
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueSetScale(int id, float x, float y, bool imm)
{
    return f_15c698(id, imm, &MovieController::SetScale, x, y);
}

/* @implements 0x15cc88 us _ZN3swg5Movie14QueueSetMatrixEiRKNS_6MatrixEb
   WHAT IT DOES: Queues a SetMatrix of the movie object.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueSetMatrix(int id, const Matrix &m, bool imm)
{
    return f_15cac8(id, imm, &MovieController::SetMatrix, m);
}

/* @implements 0x15ccb4 us _ZN3swg5Movie13QueueSetAlphaEifb
   WHAT IT DOES: Queues a SetAlpha of the movie object.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueSetAlpha(int id, float a, bool imm)
{
    return f_15c8a4(id, imm, &MovieController::SetAlpha, a);
}

/* @implements 0x15cea8 us _ZN3swg5Movie14QueueSetCxformEiRKNS_6CxformEb
   WHAT IT DOES: Queues a SetCxform (colour transform) of the movie object.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueSetCxform(int id, const Cxform &c, bool imm)
{
    return f_15cce0(id, imm, &MovieController::SetCxform, c);
}

/* @implements 0x15ced4 us _ZN3swg5Movie8f_15ced4Eib
   WHAT IT DOES: Queues a no-argument call of the movie object (next object file).
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::f_15ced4(int id, bool imm)
{
    return f_15c520(id, imm, &MovieController::f_15f6dc);
}

/* @implements 0x15cef8 us _ZN3swg5Movie8f_15cef8Eib
   WHAT IT DOES: Queues a no-argument call of the movie object (next object file).
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::f_15cef8(int id, bool imm)
{
    return f_15c520(id, imm, &MovieController::f_15f6f8);
}

/* @implements 0x15d0ac us _ZN3swg5Movie8f_15d0acEiib
   WHAT IT DOES: Queues a one-int call of the movie object (next object file).
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::f_15d0ac(int id, int v, bool imm)
{
    return f_15cf1c(id, imm, &MovieController::f_15f714, v);
}

/* @implements 0x15d0dc us _ZN3swg5Movie8f_15d0dcEib
   WHAT IT DOES: Queues a no-argument call of the movie object (next object file).
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::f_15d0dc(int id, bool imm)
{
    return f_15c520(id, imm, &MovieController::f_15f754);
}

/* @implements 0x15d100 us _ZN3swg5Movie8f_15d100Eib
   WHAT IT DOES: Queues a no-argument call of the movie object (next object file).
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::f_15d100(int id, bool imm)
{
    return f_15c520(id, imm, &MovieController::f_15f798);
}

/* @implements 0x15d124 us _ZN3swg5Movie8f_15d124Eiib
   WHAT IT DOES: Queues a one-int call of the movie object (next object file).
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::f_15d124(int id, int v, bool imm)
{
    return f_15cf1c(id, imm, &MovieController::f_15f7dc, v);
}

/* @implements 0x15d2e4 us _ZN3swg5Movie15QueueSetVisibleEibb
   WHAT IT DOES: Queues a SetVisible of the movie object.
   HOW: forwards to the queue function with the pointer-to-member constant for the call and the
   arguments passed by reference.
   WAITS: no
   entry: a0 this, a1 command id, then the call's arguments and the immediate flag; exit: v0 queued/ok */
bool Movie::QueueSetVisible(int id, bool v, bool imm)
{
    return f_15d154(id, imm, &MovieController::SetVisible, v);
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

/* @draft 0x15d410 us _ZN3swg15MovieController6RotateERKf
   (Draft: 4 words differ: retail issues the stores of m5 and m0 in the other order; both stores are
   source-ordered here and the scheduler places the second after the epilogue loads. Cause not found.)
   WHAT IT DOES: Sets the rotation angle (degrees, kept at +160) and the matrix rotation terms from its cosine and sine.
   HOW: direct field accesses.
   WAITS: no
   entry: a0 this, a1.. arguments by reference; exit: none */
void MovieController::Rotate(const float &degrees)
{
    xf.Rotate(degrees);
}

/* @draft 0x15d494 us _ZN3swg15MovieController5ScaleERKfS2_
   (Draft: retail takes v0 = this + 64 first, loads both arguments, then m0 via 64(a0) and m5 via 20(v0);
   this source gives other registers and load order. Cause not found.)
   WHAT IT DOES: Multiplies the matrix x and y scale terms.
   HOW: direct field accesses.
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
