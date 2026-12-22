/* The swg Flash-player movie object file (retail 0x15af2c to 0x15d99c).
   A swg::Movie owns a Renderer and several controller objects (set through its setters), a
   data block at +8 (movie file header, the entry table at +64) and the command queue: each
   queued call is a MovieCommand (SwgMovieCommand.cpp) holding a pointer to one of the
   MovieController member functions below. The functions are in address order. */

extern "C" float cosf(float);
extern "C" float sinf(float);
extern "C" void *memset(void *, int, unsigned);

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
    int mode;
};
struct Item244;
struct Item252 {
    char pad[24];
    int id;
    char pad28[8];
    int clip;
    int clipFrame;
    void SetRange(int a, int b)
    {
        clip = a;
        clipFrame = b;
    }
};

/* The renderer; the slots used here are named by what the callers pass. */
struct Renderer {
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4(Movie *, MovieData *);
    virtual int v5(int, MovieData *, char *, int, int);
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
    Mode mode;
};

/* A table as the movie file reader keeps them: begin, end, entry count. Its destructor only
   walks the (trivially destroyed) elements. */
template <class T>
inline void destroy(T *first, T *last)
{
    for (; first != last; ++first) {
    }
}
template <class T>
struct Vec {
    T *b, *e;
    int n;
    Vec() : b(0), e(0), n(0) {}
    T *begin() { return b; }
    T *end() { return e; }
    int size() { return e - b; }
    T &operator[](int i) { return b[i]; }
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
/* The tables' small elements, one type per table (the constructor's stores show that no two of the
   nine tables share an element type). */
struct E12b {
    int a[3];
};
struct Word80 {
    int v;
};
struct Word104 {
    int v;
};
struct MovieHeader {
    char pad[40];
    unsigned flags40;
    int frameRate;
    char pad48[144];
    int rootEntry;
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
    Vec<E12b> t68;
    Vec<Word80> w80;
    Vec<int> w92;
    Vec<Word104> w104;
    Vec<int> lists[8];   /* string offsets from the file base */
    MovieData();
    int Word92(int i)
    {
        int *p = w92.b + i;
        return *p;
    }
    const char *StringOf(int k, int i)
    {
        const char *s = "";
        if (i >= 0 && i < lists[k].size()) {
            int offset = lists[k][i];
            s = base + offset;
        }
        return s;
    }
};

}

struct Replay;
/* The key release and the key press of the command replayer (src/system/ReplayStream.cpp). */
extern "C" void ReplayKeyUp(Replay *);
extern "C" void ReplayKeyDown(Replay *);
extern "C" int SwgDataIsValid(void *);
extern "C" int SwgFindName(void *, int, const char *);
extern "C" void OpenBlock(void *data, void *file) __asm__("_ZN8SwgBlock4OpenEPc");
extern "C" int ClipOnEvent(void *clip, const swg::Event *) __asm__("_ZN3swg15MovieController7OnEventEPKi");
extern "C" void ClipDraw(void *clip) __asm__("_ZN3swg15MovieController4DrawEv");
extern "C" int ClipShownFrame(int clip) __asm__("_ZNK3swg15MovieController13GetShownFrameEv");
extern "C" void SelectorRunCommand(swg::Item252 *, const swg::Event *) __asm__("_ZN12ItemSelector10RunCommandEPK7Command");
extern "C" void RefreshHotItem(void *selector) __asm__("_Z14RefreshHotItemP12ItemSelector");
extern "C" void *PlayReplayStream(void *, void *, int, int, int, int);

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
    float elapsed;
    MovieData data;
    Renderer *renderer;
    Hook *hook224;
    Hook *hook228;
    int scriptContext;
    SoundController *sound;
    int pad240;
    unsigned item244;
    int rootName;
    Item252 *item252;
    int selectorId;
    int frameLength;
    float frameClock;
    unsigned char currentFollowsHot;
    char pad269[3];
    int selectorClip;
    int selectorFrame;
    char modesEnabled;
    char pad281[3];
    int mode;
    float pointerX, pointerY;
    int bits[8];
    signed char lastKey;

    Movie(Renderer *r, void *file, Hook *h224, Hook *h228, int v232, SoundController *snd, int v260, unsigned char v268);
    ~Movie();
    void LoadFile(void *file);
    void Restart();
    void OnEvent(const Event *e);
    void Update(float dt);
    void DrawWithMode(Mode v);
    int GetMovieNameId(int i);
    const char *GetString(int k, int i);
    void ApplyMode(Obj96 *a, Obj96 *b, int c);
    void SetRenderer(Renderer *r);
    void CheckData();
    void SetDrawHook(Hook *h);
    void SetSoundHook(Hook *h);
    void SetScriptContext(int v);
    void SetSound(SoundController *s);
    void SetFrameLength(int v);
    void SetMovieByte268(unsigned char v);
    MovieController *FindController(int id);
    void FindObject();
    void GetSelector();
    int GetSelectorId();
    int FindName(int k, const char *name);
    void CallFunction();
    void PassActionData();
    void ClearQueuedCommands();
    void RemoveQueuedCommands();
    void SetSelector(int a, int b);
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
    void RefreshSelector();
    void *PlayStream(int a, int b, int c, int d);
    char *EntryOfType0(int i);
    char *EntryOfType1(int i);
    char *EntryOfType2(int i);
    char *EntryOfType3(int i);
    char *EntryOfType4(int i);
    char *EntryOfType5(int i);
};

/* @implements 0x15d318 us _ZN3swg9MovieDataC1Ev
   WHAT IT DOES: Clears the movie file data: file base, header, nine empty tables and eight empty word lists.
   HOW: each table is three zero words (begin, end, count); the eight lists are a counted loop.
   WAITS: no
   entry: a0 the data; exit: none */
MovieData::MovieData() : base(0), header(0) {}

/* @implements 0x15af2c us _ZN3swg5MovieC2EPNS_8RendererEPvPNS_4HookES5_iPNS_15SoundControllerEih
   WHAT IT DOES: Constructs a movie: sets its flags, clears the file data, the renderer, the +244 and
   +252 objects, then installs the renderer, both hooks, the word at +232, the sound controller,
   loads the movie file and sets the word at +260 and the byte at +268.
   HOW: the flags are initialised ahead of the file data, the three pointers after it; the body
   calls the setters in order, and a throw from any of them destroys the file data.
   WAITS: no
   entry: a0 this, a1 renderer, a2 file, a3 hook, t0 hook, t1 +232 value, t2 sound controller,
   t3 +260 value, 64(sp) +268 byte; exit: none */
Movie::Movie(Renderer *r, void *file, Hook *h224, Hook *h228, int v232, SoundController *snd, int v260, unsigned char v268)
    : flag0(false), flag1(false), flag2(true), renderer(0), item244(0), item252(0)
{
    SetRenderer(r);
    SetDrawHook(h224);
    SetSoundHook(h228);
    SetScriptContext(v232);
    SetSound(snd);
    LoadFile(file);
    SetFrameLength(v260);
    SetMovieByte268(v268);
}

/* @implements 0x15b170 us _ZN3swg5MovieC1EPNS_8RendererEPvPNS_4HookES5_iPNS_15SoundControllerEih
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

/* @implements 0x15b950 us _ZN3swg5Movie8LoadFileEPv
   WHAT IT DOES: Loads the movie file into the file data and reads its header flag: bit 1 of the
   header word at +40 goes to the byte at +280; then calls the sound controller's slot 3.
   HOW: SwgBlock::Open on the data, bit test, virtual call when there is a sound controller.
   WAITS: no
   entry: a0 this, a1 file; exit: none */
void Movie::LoadFile(void *file)
{
    MovieData *d = &data;
    OpenBlock(d, file);
    modesEnabled = (d->header->flags40 >> 1) & 1;
    if (sound)
        sound->v3();
}

/* @implements 0x15ba88 us _ZN3swg5Movie7RestartEv
   WHAT IT DOES: Restarts the movie: converts the word at +260 to the float at +264, clears the key
   bits at +296 and the byte at +328, drops the +252 object, has the renderer set up the file data
   and build the +244 object from the entry the header names, and tells the sound controller.
   HOW: renderer slots 6, 4 and 5, FindName for the root name.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::Restart()
{
    int p = item244;
    frameClock = (float)frameLength;
    memset(bits, 0, sizeof(bits));
    lastKey = 0;
    elapsed = 0;
    item252 = 0;
    if (p)
        renderer->v6(p);
    MovieData *d = &data;
    renderer->v4(this, d);
    rootName = FindName(3, "_root");
    item244 = renderer->v5(0, d, d->base + d->entries[d->header->rootEntry].offset, rootName, 0);
    if (sound)
        sound->v4();
}

/* @implements 0x15bbac us _ZN3swg5Movie7OnEventEPKNS_5EventE
   WHAT IT DOES: Takes an input event while the movie runs: type 1 stores two floats (+288, +292),
   type 5 sets and type 6 clears a bit of the word array at +296 (type 5 also remembers the
   bit index at +328); then types 5 and 6 are passed to the +244 object and to the replayer the
   renderer provides, and any other type goes to the +252 object when it belongs to the current range.
   HOW: two switches on the type; the second reads the event again. The type is an enum, so an
   int store (the bit word) does not make the second read reload it, while the byte store of the
   bit index (a char, alias set 0) does (type 5 reloads it, type 6 does not).
   WAITS: no
   entry: a0 this, a1 event; exit: none */
void Movie::OnEvent(const Event *e)
{
    if (flag0)
        return;
    if (!flag2)
        return;
    switch (e->type) {
    case 1:
        pointerX = e->a.f;
        pointerY = e->g;
        break;
    case 5: {
        signed char b = e->a.bit;
        lastKey = b;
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
        ClipOnEvent((void *)item244, e);
        ReplayKeyDown((Replay *)renderer->v12());
        break;
    case 6:
        ClipOnEvent((void *)item244, e);
        ReplayKeyUp((Replay *)renderer->v12());
        break;
    default:
        if (item252 && item252->id == selectorId)
            SelectorRunCommand(item252, e);
        break;
    }
}

/* The default (identity) transform handed to a clip's Update: matrix, colour transform, zero tail. */
extern "C" Matrix g_movieIdentityMatrix;
extern "C" Cxform g_movieIdentityCxform;
struct Identity {
    Matrix matrix;
    Cxform cxform;
    float mode;
    Identity()
    {
        matrix = g_movieIdentityMatrix;
        cxform = g_movieIdentityCxform;
        mode = 0;
    }
};

/* @implements 0x15bd20 us _ZN3swg5Movie6UpdateEf
   WHAT IT DOES: Advances the running movie by dt: adds dt to the clock at +4, tells the sound controller (slot 5), then
   for every whole frame stored in +264 (the frame length in +260) clears the range, takes one frame
   off, updates the root clip with the identity transform and refreshes the +252 object; the
   remainder is topped up with the file's frame rate times dt and the +244 object is told.
   HOW: float loop with the frame-length compare at the bottom; Update is MovieController::Update.
   WAITS: no
   entry: a0 this, f12 dt; exit: none */
void Movie::Update(float dt)
{
    if (flag1)
        return;
    if (flag0)
        return;
    elapsed += dt;
    if (sound)
        sound->v5();
    while ((float)frameLength <= frameClock) {
        SetSelector(-1, 0);
        frameClock -= (float)frameLength;
        Identity t;
        ((MovieController *)item244)->Update(&t.matrix);
        RefreshSelector();
    }
    if (sound)
        sound->v6();
    frameClock += (float)data.header->frameRate * dt;
}

/* @implements 0x15bee8 us _ZN3swg5Movie12DrawWithModeENS_4ModeE
   WHAT IT DOES: Sets the mode at +284 and the +244 object's word at +308, then runs the hook's
   slots for the mode.
   HOW: hook slot 3 first, hook slot 11 last, slots 5, 6, 7 or 7 between for mode 1 or 2.
   WAITS: no
   entry: a0 this, a1 mode; exit: none */
void Movie::DrawWithMode(Mode v)
{
    if (flag0 == 0 && hook224) {
        hook224->v3();
        mode = v;
        ((Item244 *)item244)->mode = v;
        ClipDraw((void *)item244);
        if (v == 0) {
            if (mode == 1) {
                hook224->v5();
                hook224->v6();
                hook224->v7();
            } else if (mode == 2) {
                hook224->v7();
            }
        }
        hook224->v11();
    }
}

/* @implements 0x15c0f0 us _ZN3swg5Movie14GetMovieNameIdEi
   WHAT IT DOES: Returns word i of the file data's word list at +92 (data +100).
   HOW: one indexed load.
   WAITS: no
   entry: a0 this, a1 index; exit: v0 the word */
int Movie::GetMovieNameId(int i)
{
    return data.Word92(i);
}

/* @draft 0x15c098 us _ZN3swg5Movie9GetStringEii
   WHAT IT DOES: Returns the string at index i of list k in the file data, or "" when the index is out of range.
   HOW: list k is one of the eight lists at data +116; the entry is an offset from the file base.
   WAITS: no
   entry: a0 this, a1 list, a2 index; exit: v0 string
   Not exact (17 of 22 words): the same instructions, registers differ. Retail has data in v0, k * 12
   in v1 and the upper half of the "" address in a0; here that half is allocated first and takes v0,
   data v1, k * 12 a0, because the first scheduling pass issues it before this + 8. Taking the list's address ahead of the range test is further off. */
const char *Movie::GetString(int k, int i)
{
    return data.StringOf(k, i);
}

/* @implements 0x15c2a4 us _ZN3swg5Movie9ApplyModeEPNS_5Obj96ES2_i
   WHAT IT DOES: Sets the mode of the first object from the second's (or the default) and, when it
   changed against the stored mode, calls the hook's slots for it.
   HOW: switch on the mode: 0 slot 7, 1 slot 4, 2 slots 5 and 6.
   WAITS: no
   entry: a0 this, a1 first, a2 second, a3 default; exit: none */
void Movie::ApplyMode(Obj96 *a, Obj96 *b, int c)
{
    if (hook224) {
        int m = b->mode;
        if (m == 0)
            a->mode = c;
        else
            a->mode = m;
        int s = a->mode;
        if (s != mode) {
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
            mode = a->mode;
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

/* @implements 0x15b934 us _ZN3swg5Movie9CheckDataEv
   WHAT IT DOES: Calls SwgDataIsValid on the movie.
   HOW: passes this through.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::CheckData()
{
    SwgDataIsValid(this);
}

/* @implements 0x15b9bc us _ZN3swg5Movie11SetDrawHookEPNS_4HookE
   WHAT IT DOES: Sets the controller object at +224 and, when there is one, attaches it to this
   movie (its virtual slot 2).
   HOW: store, null check, virtual call.
   WAITS: no
   entry: a0 this, a1 controller; exit: none */
void Movie::SetDrawHook(Hook *h)
{
    hook224 = h;
    if (h)
        h->Attach(this);
}

/* @implements 0x15b9f8 us _ZN3swg5Movie12SetSoundHookEPNS_4HookE
   WHAT IT DOES: Sets the controller object at +228 and attaches it to this movie.
   HOW: as SetDrawHook.
   WAITS: no
   entry: a0 this, a1 controller; exit: none */
void Movie::SetSoundHook(Hook *h)
{
    hook228 = h;
    if (h)
        h->Attach(this);
}

/* @implements 0x15ba34 us _ZN3swg5Movie16SetScriptContextEi
   WHAT IT DOES: Sets the word at +232.
   HOW: one store.
   WAITS: no
   entry: a0 this, a1 value; exit: none */
void Movie::SetScriptContext(int v)
{
    scriptContext = v;
}

/* @implements 0x15ba3c us _ZN3swg5Movie8SetSoundEPNS_15SoundControllerE
   WHAT IT DOES: Sets the sound controller at +236 and attaches it to this movie.
   HOW: as SetDrawHook.
   WAITS: no
   entry: a0 this, a1 controller; exit: none */
void Movie::SetSound(SoundController *s)
{
    sound = s;
    if (s)
        s->Attach(this);
}

/* @implements 0x15ba78 us _ZN3swg5Movie14SetFrameLengthEi
   WHAT IT DOES: Sets the word at +260.
   HOW: one store.
   WAITS: no
   entry: a0 this, a1 value; exit: none */
void Movie::SetFrameLength(int v)
{
    frameLength = v;
}

/* @implements 0x15ba80 us _ZN3swg5Movie15SetMovieByte268Eh
   WHAT IT DOES: Sets the byte at +268: whether the current item follows the hot one (SetHotItem).
   HOW: one store.
   WAITS: no
   entry: a0 this, a1 value; exit: none */
void Movie::SetMovieByte268(unsigned char v)
{
    currentFollowsHot = v;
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

/* @implements 0x15c014 us _ZN3swg5Movie10FindObjectEv
   WHAT IT DOES: Calls the renderer's virtual slot 7.
   HOW: virtual call on the renderer at +220.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::FindObject()
{
    renderer->v7();
}

/* @implements 0x15c03c us _ZN3swg5Movie11GetSelectorEv
   WHAT IT DOES: Calls the renderer's virtual slot 8.
   HOW: virtual call on the renderer at +220.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::GetSelector()
{
    renderer->v8();
}

/* @implements 0x15c064 us _ZN3swg5Movie13GetSelectorIdEv
   WHAT IT DOES: Returns the word at +24 of the object at +252, or -1 when there is none.
   HOW: null check.
   WAITS: no
   entry: a0 this; exit: v0 value */
int Movie::GetSelectorId()
{
    return item252 ? item252->id : -1;
}

/* @implements 0x15c07c us _ZN3swg5Movie8FindNameEiPKc
   WHAT IT DOES: Calls SwgFindName on the data block at +8, passing the selector through.
   HOW: this + 8, tail value returned.
   WAITS: no
   entry: a0 this, a1 selector; exit: v0 result */
int Movie::FindName(int k, const char *name)
{
    return SwgFindName(&data, k, name);
}

/* @implements 0x15c104 us _ZN3swg5Movie12CallFunctionEv
   WHAT IT DOES: Calls the sound controller's virtual slot 7, if there is one.
   HOW: null check, virtual call.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::CallFunction()
{
    if (sound)
        sound->v7();
}

/* @implements 0x15c13c us _ZN3swg5Movie14PassActionDataEv
   WHAT IT DOES: Calls the sound controller's virtual slot 8, if there is one.
   HOW: null check, virtual call.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::PassActionData()
{
    if (sound)
        sound->v8();
}

/* @implements 0x15c174 us _ZN3swg5Movie19ClearQueuedCommandsEv
   WHAT IT DOES: Calls the renderer's virtual slot 10.
   HOW: virtual call on the renderer at +220.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::ClearQueuedCommands()
{
    renderer->v10();
}

/* @implements 0x15c19c us _ZN3swg5Movie20RemoveQueuedCommandsEv
   WHAT IT DOES: Calls the renderer's virtual slot 11.
   HOW: virtual call on the renderer at +220.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::RemoveQueuedCommands()
{
    renderer->v11();
}

/* @implements 0x15c1c4 us _ZN3swg5Movie11SetSelectorEii
   WHAT IT DOES: Stores a range start (+256) and, unless it is -1, the range end (+272) and
   GetShownFrame of it (+276).
   HOW: stores, one call.
   WAITS: no
   entry: a0 this, a1 start, a2 end; exit: none */
void Movie::SetSelector(int a, int b)
{
    selectorId = a;
    if (a != -1) {
        selectorClip = b;
        selectorFrame = ClipShownFrame(b);
    }
}

/* @implements 0x15c200 us _ZN3swg5Movie15RefreshSelectorEv
   WHAT IT DOES: Refreshes the object at +252 from the stored range: with no range the object is
   cleared; otherwise the renderer provides one for the range start, it receives the range end
   and its derived value, and when it is a new object it is stored and RefreshHotItem is run on it.
   HOW: renderer virtual slot 8, then the two range words are passed to a setter, so both are loaded before either
   is stored (the stored int and the loaded int would otherwise be ordered), compare with the old object.
   WAITS: no
   entry: a0 this; exit: none */
void Movie::RefreshSelector()
{
    if (selectorId == -1) {
        item252 = 0;
        return;
    }
    Item252 *n = renderer->v8(selectorId);
    n->SetRange(selectorClip, selectorFrame);
    if (n != item252) {
        item252 = n;
        RefreshHotItem(n);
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

/* @implements 0x15c35c us _ZN3swg5Movie10PlayStreamEiiii
   WHAT IT DOES: Asks the renderer for an object from three values, then builds the movie-side
   object from it with the movie's +244 object and the four values.
   HOW: virtual slot 12 of the renderer, then PlayReplayStream.
   WAITS: no
   entry: a0 this, a1..a3 and t0 values; exit: v0 the built object */
void *Movie::PlayStream(int a, int b, int c, int d)
{
    void *r = renderer->v12();
    return PlayReplayStream(r, (void *)item244, a, b, c, d);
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
