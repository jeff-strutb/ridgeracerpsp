/* The race's car manager (retail 0x0ca814 to 0x0cb358): the list of cars the race draws.
   It keeps one entry per car (a kind, a depth key, the car's model and the car's name sprite
   row) plus an array of pointers to the entries that is sorted by the depth key each frame,
   and draws every car in that order: a stencil pass, the models with their colour fade by
   distance, the light trails and the lamp flares, and then the rivals' names. */

struct Matrix;
void LoadTransform(const Matrix *);

#define VFPU_BEGIN ".set push\n\t.set noreorder\n\t"
#define VFPU_END "\n\t.set pop"

struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

struct Mat {
    float m[16];
} __attribute__((aligned(16)));

/* The race view: the part used here is the view matrix, the projection and the distance scale. */
struct View {
    char p0[288];
    Mat view;
    Mat proj;
    char p416[80];
    float scale;
};

/* A car's model state as the draw reads it. */
struct Model {
    int data;
    unsigned int *dl;
    char p8[8];
    Mat world;
    char p80[112];
    Vec4 box;
    char p208[1420];
    unsigned int boneCmd;
    unsigned int envColour;
    char p1636[76];
};

struct CarModel {
    char p0[288];
    Model model;
    char res[16];
    char table[709];
    signed char lightsOn;
    signed char detail;
    signed char hiddenBits;
    signed char inJump;
    void UpdateWorldMatrix(Mat *world) __asm__("_ZN9CCarModel17UpdateWorldMatrixEP3Mat");
    void Draw() __asm__("_ZN9CCarModel4DrawEv");
    void DrawFirstPass() __asm__("_ZN9CCarModel13DrawFirstPassEv");
    void DrawFaded(int arg) __asm__("_ZN9CCarModel9DrawFadedEi");
    void StepLights() __asm__("_ZN9CCarModel10StepLightsEv");
    unsigned int *DrawHeadLightFlares(unsigned int *list) __asm__("_ZN9CCarModel19DrawHeadLightFlaresEPj");
};

extern "C" {
unsigned int *WriteStencilBegin(unsigned int *p);
unsigned int *WriteStencilOff(unsigned int *p);
unsigned int *WriteRenderState(unsigned int *p);
unsigned int *WriteStencilEnd(unsigned int *p);
unsigned int *BeginLightTrails(unsigned int *p);
unsigned int *EndLightTrails(unsigned int *p, const Mat *v);
unsigned int *BeginFlarePass(View *v, unsigned int *p);
unsigned int *EndFlarePass(unsigned int *p) __asm__("_Z12EndFlarePassv");
unsigned int *DrawLightTrails(void *t, const Mat *m, signed char visible, unsigned int *p);
void ApplyPalettes(void *res);
void ResetLights(void *table);
void SetModelTint(Model *m, unsigned int colour);
int CViewInSphere(View *view, Vec4 *pos, float r);
void LoadNameFont(void);
int ReleaseNameFont(void);
unsigned int *WriteNameState(unsigned int *p);
void *EndNames(void *p);
}

/* A name sprite row (DispName.cpp, which defines its constructor and destructor). */
/* Stand-ins for the constructor and destructor DispName.cpp defines; their names carry the
   retail addresses so the calls made here resolve to them. */
struct f_0e69a0 {
    f_0e69a0();
};
struct f_0e69c8 {
    ~f_0e69c8();
};

class CDispName : public f_0e69a0, public f_0e69c8 {
public:
    void Regist(const char *name);
    void FreeSprites();
    unsigned int *Render(View *cam, Vec4 *pos, unsigned int *dl) __asm__("_ZN9CDispName6RenderEP10CameraViewP4Vec4Pj");
    char data[24];
};

struct CarEntry {
    int kind;
    float key;
    CarModel *car;
    CDispName name;
};

struct CarSwitch {
    char p0[664];
    int on;
};

class CCarManager {
public:
    int CarListAllocate(int count);
    void CarListFree();
    void CarListSet(int i, CarModel *car, int kind, const char *name);
    void StepCarLights(CarSwitch *sw);
    void SortEntriesByDepth(int lo, int hi);
    void SortCars();
    unsigned int *DrawCars(int flags, View *view, unsigned int *dl);
    unsigned int *CarManagerDrawSubScreenCars(View *view, unsigned int *dl);
    unsigned int *CarManagerDrawNames(int flags, View *view, unsigned int *dl);

    int n;
    CarEntry *entries;
    CarEntry **order;
};

/* @implements 0x0ca814 us CarListAllocate
   WHAT IT DOES: Allocates the entry array (one entry per car, each with an empty name row) and
   the array of entry pointers, points each pointer at its entry, loads the name font and
   records the count. Returns 0, or -1 when an allocation fails (nothing kept then). */
int CCarManager::CarListAllocate(int count)
{
    entries = new CarEntry[count];
    if (!entries)
        return -1;
    order = new CarEntry *[count];
    if (!order) {
        delete[] entries;
        entries = 0;
        return -1;
    }
    for (int i = 0; i < count; i++)
        order[i] = &entries[i];
    n = count;
    LoadNameFont();
    return 0;
}

/* @implements 0x0ca98c us CarListFree
   WHAT IT DOES: Frees every name row, unloads the name font, frees both arrays and clears the
   count. */
void CCarManager::CarListFree()
{
    for (int i = 0; i < n; i++)
        entries[i].name.FreeSprites();
    ReleaseNameFont();
    if (order) {
        delete[] order;
        order = 0;
    }
    if (entries) {
        delete[] entries;
        entries = 0;
    }
    n = 0;
}

/* @implements 0x0caa5c us CarListSet
   WHAT IT DOES: Fills in one car's entry: its kind, its model and its name. Nothing when the
   list is not allocated or the index is out of range. */
void CCarManager::CarListSet(int i, CarModel *car, int kind, const char *name)
{
    CarEntry *e = entries;
    if (e && i < n) {
        e[i].kind = kind;
        e[i].car = car;
        e[i].name.Regist(name);
    }
}

/* @implements 0x0caab4 us _ZN11CCarManager13StepCarLightsEP9CarSwitch
   WHAT IT DOES: Steps every car's lights for the frame and, when the given switch is on,
   updates its light trails. */
void CCarManager::StepCarLights(CarSwitch *sw)
{
    for (int i = 0; i < n; i++) {
        entries[i].car->StepLights();
        if (sw && sw->on)
            ResetLights(entries[i].car->table);
    }
}

/* @implements 0x0cab50 us SortEntriesByDepth
   WHAT IT DOES: Quicksort of the entry pointers [lo, hi] by their depth key, ascending. */
void CCarManager::SortEntriesByDepth(int lo, int hi)
{
    if (lo >= hi)
        return;
    CarEntry **a = order;
    int mid = (lo + hi) / 2;
    CarEntry *pivot = a[mid];
    a[mid] = a[lo];
    int last = lo;
    for (int i = lo + 1; i <= hi; i++) {
        if (a[i]->key < pivot->key) {
            last++;
            CarEntry *t = a[last];
            a[last] = a[i];
            a[i] = t;
        }
    }
    a[lo] = a[last];
    a[last] = pivot;
    SortEntriesByDepth(lo, last - 1);
    SortEntriesByDepth(last + 1, hi);
}

/* @implements 0x0cac40 us _ZN11CCarManager8SortCarsEv
   WHAT IT DOES: Takes each car's distance as its key and sorts the entry pointers by it. */
void CCarManager::SortCars()
{
    for (int i = 0; i < n; i++)
        entries[i].key = entries[i].car->model.world.m[14];
    SortEntriesByDepth(0, n - 1);
}

/* Works out the depth range command of a model's place with the vector unit. */
static inline void SetDepthRange(Model *m)
{
    const Mat *w = &m->world;
    unsigned int depth;
    __asm__ volatile(VFPU_BEGIN
                     "lv.q C310.q, 48(%1)\n\t"
                     "vmov.q C330.q, C310.q\n\t"
                     "vadd.s S332.s, S332.s, S102.s\n\t"
                     "vtfm4.q C300.q, E700.q, C310.q\n\t"
                     "vtfm4.q C320.q, E700.q, C330.q\n\t"
                     "vrcp.s S303.s, S303.s\n\t"
                     "vrcp.s S323.s, S323.s\n\t"
                     "vscl.t C300.t, C300.t, S303.s\n\t"
                     "vscl.t C320.t, C320.t, S323.s\n\t"
                     "vsub.s S302.s, S322.s, S302.s\n\t"
                     "vmul.s S302.s, S302.s, S100.s\n\t"
                     "vadd.s S302.s, S302.s, S101.s\n\t"
                     "sv.s S302.s, %0" VFPU_END
                     : "=m"(depth) : "r"(w));
    m->boneCmd = (depth >> 8) | 0x47000000;
}

/* Adds a car's light trails to the list; a hidden car's only end. */
static inline unsigned int *DrawCarTrails(CarModel *car, unsigned int *dl)
{
    if (car->hiddenBits)
        return DrawLightTrails(car->table, 0, 0, dl);
    return DrawLightTrails(car->table, &car->model.world, car->lightsOn, dl);
}

/* @draft 0x0cac88 us _ZN11CCarManager8DrawCarsEiP4ViewPj
   WHAT IT DOES: Draws every car for the frame; the flag bits are 1: leave the player kind
   out, 2: leave the player kind's light trails out, 4: draw the third kind's second pass only
   when close. It loads the depth scale into the vector unit and gives each visible car the
   depth range command; then, with the stencil state, draws each car that is inside the view
   (hidden ones are marked) with a colour that fades with distance, then the light trails of the
   cars, then the lamp flares.
   HOW: five passes over the entries, the last four in the sorted order: depth range, first
   pass (white up to 15000 units away, black from 30000, even steps between), second pass, light
   trails, flares. The third kind's second pass has an opacity, 128 or none.
   Remaining difference: 2 words: in the opacity pass the first schedule moves both arguments of
   the faded draw, a0 and a1, above the test of the flag; retail moves a0 only. So the loop keeps
   its ten blocks (with eleven a0 stays at the calls too, 53 lines worse), and in retail the block
   that tests the distance still sets the opacity when that schedule runs.
   WAITS: no
   entry: the flags, the view, the end of the GE list; exit: the new end of the list */
unsigned int *CCarManager::DrawCars(int flags, View *view, unsigned int *dl)
{
    Vec4 k = { -32768.0f, 32767.0f, 500.0f, 0.0f };
    int i;
    CarModel *car;
    int amount;

    LoadTransform((const Matrix *)&view->proj);
    __asm__ volatile("lv.q C100.q, %0" : : "m"(k));
    for (i = 0; i < n; i++) {
        car = entries[i].car;
        if (car->hiddenBits)
            continue;
        SetDepthRange(&car->model);
    }
    dl = WriteStencilBegin(dl);
    for (i = 0; i < n; i++) {
        int two = 2;
        CarEntry *e = order[i];
        car = e->car;
        if (car->hiddenBits)
            continue;
        if (!car->inJump) {
            if (!CViewInSphere(view, &car->model.box, 2500.0f)) {
                car->hiddenBits = two;
                continue;
            }
        }
        int kind = order[i]->kind;
        if (kind == 0 && (flags & 1))
            continue;
        if (kind == two)
            continue;
        float scale = view->scale;
        amount = (int)(car->model.world.m[14] / scale);
        int level = 0;
        if (kind) {
            level = 1;
            if (amount < -19999) {
                level = amount < -29999;
                level += 2;
            }
        }
        car->detail = level;
        unsigned int col = 0xffffff;
        if (amount < -14999) {
            if (amount < -29999) {
                col = 0;
            } else {
                int c = -30000 - amount;
                c = c * 255 / -15000;
                col = c | (c << 8) | (c << 16);
            }
        }
        Model *m = &car->model;
        SetModelTint(m, col);
        m->dl = dl;
        car->DrawFirstPass();
        dl = m->dl;
    }
    dl = WriteRenderState(WriteStencilOff(dl));
    for (i = 0; i < n; i++) {
        CarEntry *e = order[i];
        car = e->car;
        if (car->hiddenBits)
            continue;
        if (e->kind == 0 && (flags & 1))
            continue;
        Model *m = &car->model;
        m->dl = dl;
        ApplyPalettes(car->res);
        amount = 128;
        if (order[i]->kind == 2) {
            if (flags & 4) {
                float scale = view->scale;
                if ((int)(car->model.world.m[14] / scale) >= -1899)
                    amount = 0;
            }
            if (amount)
                car->DrawFaded(amount);
        } else {
            car->Draw();
        }
        dl = m->dl;
    }
    dl = BeginLightTrails(WriteStencilEnd(dl));
    for (i = 0; i < n; i++) {
        CarEntry *e = order[i];
        car = e->car;
        if (e->kind == 0 && (flags & 2))
            continue;
        if (e->kind == 2)
            continue;
        dl = DrawCarTrails(car, dl);
    }
    dl = BeginFlarePass(view, EndLightTrails(dl, &view->view));
    for (i = 0; i < n; i++) {
        CarEntry *e = order[i];
        car = e->car;
        if (car->hiddenBits)
            continue;
        if (e->kind == 0 && (flags & 1))
            continue;
        dl = car->DrawHeadLightFlares(dl);
    }
    return EndFlarePass(dl);
}

/* @implements 0x0cb114 us CarManagerDrawSubScreenCars
   WHAT IT DOES: Draws the shadow-side pass of the rival cars, last entry first: each car that
   is still visible (not marked hidden by bit 0) and is not a player kind is placed in the
   view, tested against the view (hidden and skipped when outside), given its fade level from
   its distance (none for the third kind) and drawn with its colour reset; the third kind gets
   a second draw when it is close enough. Returns the end of the list. */
unsigned int *CCarManager::CarManagerDrawSubScreenCars(View *view, unsigned int *dl)
{
    dl = WriteRenderState(dl);
    for (int i = n - 1; i >= 0; i--) {
        int rival = 2;
        CarModel *car = order[i]->car;
        if ((unsigned char)car->hiddenBits & 1)
            continue;
        if (order[i]->kind == 0)
            continue;
        car->UpdateWorldMatrix(&view->view);
        if (!CViewInSphere(view, &car->model.box, 2500.0f)) {
            car->hiddenBits = rival;
            continue;
        }
        int level = 0;
        if (order[i]->kind != rival) {
            float sc = view->scale;
            float z = car->model.world.m[14];
            int d = (int)(z / sc);
            level = d < -29999;
            level += 2;
        }
        car->detail = level;
        Model *m = &car->model;
        SetModelTint(m, 0);
        m->dl = dl;
        ApplyPalettes(car->res);
        if (order[i]->kind != rival) {
            car->Draw();
        } else {
            float sc = view->scale;
            if ((int)(car->model.world.m[14] / sc) < -1499)
                car->DrawFaded(128);
        }
        dl = m->dl;
    }
    return WriteStencilEnd(dl);
}

/* @implements 0x0cb2ac us _ZN11CCarManager19CarManagerDrawNamesEiP4ViewPj
   WHAT IT DOES: Draws the rivals' names: for every entry that is not a player kind and whose
   car is visible, adds the name row standing over the car's position. Returns the end of the
   list. */
unsigned int *CCarManager::CarManagerDrawNames(int flags, View *view, unsigned int *dl)
{
    dl = WriteNameState(dl);
    for (int i = 0; i < n; i++) {
        if (order[i]->kind == 0)
            continue;
        if (order[i]->car->hiddenBits)
            continue;
        dl = order[i]->name.Render(view, &order[i]->car->model.box, dl);
    }
    return (unsigned int *)EndNames(dl);
}
