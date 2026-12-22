/* The controller with the player's choice of buttons. The layout has seven actions; each offers a few
   assignments, each naming its kind and up to three buttons. The controller keeps the chosen
   assignment of every action (sel) and the one the option menu is changing (tmp), and reads every
   action through the chosen one. The actions: 0 steering, 1 steering by other buttons, 2 gas,
   3 brake, 4 gears, 5 view, 6 side brake. */
#include <stdlib.h>
#include "rr/rr_os.h"
#include "system/CustomController.h"
#include "system/Pad.h"

/* The kinds: below KIND_LEVEL the buttons are masks, from it on numbers of inputs. */
enum { KIND_LEVEL = 2, KIND_AXIS = 3, KIND_AXIS2 = 4, KIND_TWO_AXES = 5, KIND_NONE = 255 };
enum { ACTION_GAS = 2, ACTION_BRAKE = 3, ACTION_GEARS = 4, ACTION_VIEW = 5, ACTION_NITRO = 6 };

static void OpenSlot(CController *self, int port, uint8_t delay, uint8_t rate)
{
    CCustomController_Open((CCustomController *)self, port, delay, rate);
}

static void FiniSlot(CController *self)   { CCustomController_Fini((CCustomController *)self); }
static void DeleteSlot(CController *self) { CCustomController_Delete((CCustomController *)self); }

const CControllerVtbl g_CCustomControllerVtbl = { OpenSlot, FiniSlot, DeleteSlot, CController_Update };

void CCustomController_Init(CCustomController *self)
{
    CController_Init(&self->base);
    self->base.vt = &g_CCustomControllerVtbl;
}

/* @from 0x043f44 */
void CCustomController_Fini(CCustomController *self)
{
    CController_Fini(&self->base);
}

/* @from 0x043f54 */
void CCustomController_Delete(CCustomController *self)
{
    CCustomController_Fini(self);
    free(self);
}

/* The mask of an input's number, -1 for none. */
static int Mask(int b)
{
    return (uint32_t)b < CONTROLLER_INPUTS ? g_buttonMask[b] : -1;
}

/* How strongly an input is pressed; 0 for none. */
static int Level(const CCustomController *self, int b)
{
    return (uint32_t)b < CONTROLLER_INPUTS ? self->base.level[b] : 0;
}

/* The mode, or 3 while the port is not open. */
static int ActiveMode(const CCustomController *self)
{
    return g_portTable[self->base.port] != -1 ? self->base.mode : 3;
}

static const Assign *Chosen(const CCustomController *self, int i)
{
    return &g_layoutTable[0][i].assign[self->sel[0][i]];
}

/* The pad's button an action is done with; second: the other one of an action with two. */
static uint32_t PadButton(const CCustomController *self, int i, int second)
{
    static const struct { int32_t input; uint32_t button; } map[10] = {
        { 0x4, PAD_UP }, { 0x8, PAD_RIGHT }, { 0x10, PAD_DOWN }, { 0x20, PAD_LEFT }, { 0x100, PAD_L },
        { 0x200, PAD_R }, { 0x400, PAD_TRIANGLE }, { 0x800, PAD_CIRCLE }, { 0x1000, PAD_CROSS },
        { 0x2000, PAD_SQUARE }
    };
    const Assign *a = Chosen(self, i);
    int b = second ? a->button1 : a->button0, mask = (a->kind & 0xf) < KIND_LEVEL ? b : Mask(b);
    uint32_t r = 0;
    int k;

    for (k = 0; k < RR_COUNT(map); k++)
        if (mask != -1 && (mask & map[k].input))
            r |= map[k].button;
    return r;
}

/* A pad with triggers: they press whatever the layout has for gas and brake. So do a touch screen's pedals, and
   its other controls for the rest. */
static void ShareDriveButtons(const CCustomController *self)
{
    os_pad_set_drive_buttons(PadButton(self, ACTION_GAS, 0), PadButton(self, ACTION_BRAKE, 0));
    os_touch_set_drive_buttons(PadButton(self, ACTION_NITRO, 0), PadButton(self, ACTION_VIEW, 0),
                               PadButton(self, ACTION_GEARS, 1), PadButton(self, ACTION_GEARS, 0));
    /* the car steers by twice the stick's way from 64 to 200 of 256 (CRidgeMycar_ReadInput) */
    os_pad_set_stick_range(64.0f / 256.0f, 200.0f / 256.0f);
}

/* @from 0x0425b0
   Opens the pad, with every action's first assignment chosen. */
void CCustomController_Open(CCustomController *self, int port, uint8_t delay, uint8_t rate)
{
    int j;

    CController_Open(&self->base, port, delay, rate);
    for (j = 0; j < CONTROLLER_ACTIONS; j++) {
        self->sel[0][j] = 0;
        self->tmp[j] = 0;
    }
    ShareDriveButtons(self);
}

/* @from 0x042640
   Steps action i's pending assignment to the next one; 1 when it is already the last. */
int CCustomController_NextAssignment(CCustomController *self, int i)
{
    if (self->tmp[i] < CCustomController_AssignmentCount(self, i) - 1) {
        self->tmp[i]++;
        return 0;
    }
    return 1;
}

/* @from 0x042698
   Steps action i's pending assignment to the previous one; 1 when it is already the first. */
int CCustomController_PrevAssignment(CCustomController *self, int i)
{
    if (self->tmp[i] == 0)
        return 1;
    self->tmp[i]--;
    return 0;
}

/* @from 0x0426c0
   Copies the chosen assignments into the pending ones. */
void CCustomController_LoadPending(CCustomController *self)
{
    int j;

    if (ActiveMode(self) > 0)
        return;
    for (j = 0; j < CONTROLLER_ACTIONS; j++)
        self->tmp[j] = self->sel[0][j];
}

/* @from 0x042730
   Chooses the pending assignments. */
void CCustomController_CommitPending(CCustomController *self)
{
    int j;

    if (ActiveMode(self) > 0)
        return;
    for (j = 0; j < CONTROLLER_ACTIONS; j++)
        self->sel[0][j] = self->tmp[j];
    ShareDriveButtons(self);
}

/* @from 0x0427a0
   Makes every action's pending assignment the first. */
void CCustomController_ResetPending(CCustomController *self)
{
    int j;

    for (j = 0; j < CONTROLLER_ACTIONS; j++)
        self->tmp[j] = 0;
    if (ActiveMode(self) != 0)
        return;
    for (j = 0; j < CONTROLLER_ACTIONS; j++)
        CCustomController_SetPending(self, j, 0);
}

/* @from 0x042888
   The chosen assignment of action i, -1 for no such action. */
int CCustomController_ChosenAssignment(CCustomController *self, int i)
{
    if (self->base.mode > 0)
        return 0;
    if ((uint32_t)i < CONTROLLER_ACTIONS)
        return self->sel[0][i];
    return -1;
}

/* @from 0x0428c0
   Chooses assignment v for action i, if the action offers it. */
void CCustomController_ChooseAssignment(CCustomController *self, int mode, int i, int v)
{
    if (mode > 0)
        return;
    if ((uint32_t)i < CONTROLLER_ACTIONS && v < g_layoutTable[0][i].count && v >= 0) {
        self->sel[0][i] = (uint8_t)v;
        ShareDriveButtons(self);
    }
}

/* @from 0x042924
   Makes v the pending assignment of action i if the action offers it: 0 when it did, else 1. */
int CCustomController_SetPending(CCustomController *self, int i, int v)
{
    if (ActiveMode(self) > 0)
        return 1;
    if ((uint32_t)i >= CONTROLLER_ACTIONS)
        return 1;
    if (v < 0 || v >= CCustomController_AssignmentCount(self, i))
        return 1;
    self->tmp[i] = (uint8_t)v;
    return 0;
}

/* An action's three buttons as masks, -1 for none. */
static void ButtonMasks(CCustomController *self, int i, int out[3])
{
    int k;

    out[0] = CCustomController_AssignedButton0(self, i);
    out[1] = CCustomController_AssignedButton1(self, i);
    out[2] = CCustomController_AssignedButton2(self, i);
    if (CCustomController_AssignmentKind(self, i) >= KIND_LEVEL)
        for (k = 0; k < 3; k++)
            out[k] = Mask(out[k]);
}

/* @from 0x0429c4
   Counts the clashes of the pending layout: compares the buttons of every pair of actions, counts
   each clash for both of them in out[7], and returns their number. The chosen layout is put back,
   then the pending one is chosen, as in the original. */
int CCustomController_CountClashes(CCustomController *self, uint8_t *out)
{
    uint8_t save[1][CONTROLLER_ACTIONS];
    int a[3], b[3];
    int n = 0;
    int i, j, k, m;

    if (ActiveMode(self) > 0)
        return 0;
    CCustomController_SaveChosen(self, save);
    CCustomController_CommitPending(self);
    for (j = 0; j < CONTROLLER_ACTIONS; j++)
        out[j] = 0;
    for (i = 0; i < CONTROLLER_ACTIONS; i++) {
        ButtonMasks(self, i, a);
        for (k = CONTROLLER_ACTIONS - 1; k > i; k--) {
            ButtonMasks(self, k, b);
            for (j = 0; j < 3; j++) {
                if (a[j] == -1)
                    continue;
                for (m = 0; m < 3; m++) {
                    if (a[j] == b[m]) {
                        n++;
                        out[i]++;
                        out[k]++;
                    }
                }
            }
        }
    }
    CCustomController_RestoreChosen(self, save);
    CCustomController_CommitPending(self);
    return n;
}

/* @from 0x042e1c
   Chooses assignment v for every action that offers it, the first for the others. */
void CCustomController_SetAllAssignments(CCustomController *self, int v)
{
    int j;

    CCustomController_ResetPending(self);
    for (j = 0; j < CONTROLLER_ACTIONS; j++)
        CCustomController_SetPending(self, j, v);
    CCustomController_CommitPending(self);
}

/* @from 0x042ed4
   The steering's chosen assignment. */
int CCustomController_HandleAssignment(CCustomController *self)
{
    return CCustomController_ChosenAssignment(self, 0);
}

/* @from 0x042ef0 */
int CCustomController_HeldCircleOrCross(CCustomController *self)
{
    return CCustomController_Held(self, 0x800) || CCustomController_Held(self, 0x1000);
}

/* @from 0x042f18 */
int CCustomController_HeldSquareOrTriangle(CCustomController *self)
{
    return CCustomController_Held(self, 0x2000) || CCustomController_Held(self, 0x400);
}

/* @from 0x042f40
   The steering held: action 0's times 255 when it is not 0, else action 1's. */
int CCustomController_HeldHandle(CCustomController *self)
{
    int v = CCustomController_ActionDirectionHeld(self, 0);

    if (v)
        return v * 255;
    return CCustomController_ActionDirectionHeld(self, 1);
}

/* @from 0x042f90
   Left or right held, on the directional buttons and on the stick, added. */
int CCustomController_HeldHorizontal(CCustomController *self)
{
    return CCustomController_DirectionHeld(self, 0x20, 0x8)
         + CCustomController_DirectionHeld(self, 0x4000, 0x8000);
}

/* @from 0x042fe0
   Down or up held, the same way. */
int CCustomController_HeldVertical(CCustomController *self)
{
    return CCustomController_DirectionHeld(self, 0x10, 0x4)
         + CCustomController_DirectionHeld(self, 0x20000, 0x10000);
}

/* @from 0x043030 */
int CCustomController_PressedCircleOrCross(CCustomController *self)
{
    return CCustomController_Trig(self, 0x800) || CCustomController_Trig(self, 0x1000);
}

/* @from 0x043058 */
int CCustomController_PressedSquareOrTriangle(CCustomController *self)
{
    return CCustomController_Trig(self, 0x2000) || CCustomController_Trig(self, 0x400);
}

/* @from 0x043080 */
int CCustomController_PressedCircleOrCross2(CCustomController *self)
{
    return CCustomController_Trig(self, 0x800) || CCustomController_Trig(self, 0x1000);
}

/* @from 0x0430a8 */
int CCustomController_PressedSquareOrTriangle2(CCustomController *self)
{
    return CCustomController_Trig(self, 0x2000) || CCustomController_Trig(self, 0x400);
}

/* @from 0x0430d0
   The steering just pressed, on action 0 or else on action 1. */
int CCustomController_PressedHandle(CCustomController *self)
{
    int v = CCustomController_ActionDirectionPressed(self, 0);

    return v ? v : CCustomController_ActionDirectionPressed(self, 1);
}

/* @from 0x04311c */
int CCustomController_PressedHorizontal(CCustomController *self)
{
    return CCustomController_DirectionPressed(self, 0x20, 0x8)
         + CCustomController_DirectionPressed(self, 0x4000, 0x8000);
}

/* @from 0x04316c */
int CCustomController_PressedVertical(CCustomController *self)
{
    return CCustomController_DirectionPressed(self, 0x10, 0x4)
         + CCustomController_DirectionPressed(self, 0x20000, 0x10000);
}

/* @from 0x0431bc */
int CCustomController_RepeatCircleOrCross(CCustomController *self)
{
    return CCustomController_Repeat(self, 0x800) || CCustomController_Repeat(self, 0x1000);
}

/* @from 0x0431e4 */
int CCustomController_RepeatSquareOrTriangle(CCustomController *self)
{
    return CCustomController_Repeat(self, 0x2000) || CCustomController_Repeat(self, 0x400);
}

/* @from 0x04320c */
int CCustomController_RepeatHorizontal(CCustomController *self)
{
    return CCustomController_DirectionRepeat(self, 0x20, 0x8)
         + CCustomController_DirectionRepeat(self, 0x4000, 0x8000);
}

/* @from 0x04325c */
int CCustomController_RepeatVertical(CCustomController *self)
{
    return CCustomController_DirectionRepeat(self, 0x10, 0x4)
         + CCustomController_DirectionRepeat(self, 0x20000, 0x10000);
}

/* @from 0x0432ac
   The steering repeating, on action 0 or else on action 1. */
int CCustomController_RepeatHandle(CCustomController *self)
{
    int v = CCustomController_ActionDirectionRepeat(self, 0);

    return v ? v : CCustomController_ActionDirectionRepeat(self, 1);
}

/* The second button's level less the first's. */
static int LevelDifference(CCustomController *self, int i)
{
    return Level(self, CCustomController_AssignedButton1(self, i))
         - Level(self, CCustomController_AssignedButton0(self, i));
}

/* @from 0x0432f8
   The stick's steering: the difference of its two levels, and for two axes the third level in the
   high half. */
int CCustomController_HandleAnalog(CCustomController *self)
{
    int t = CCustomController_AssignmentKind(self, 0);

    if (t == KIND_AXIS || t == KIND_AXIS2)
        return LevelDifference(self, 0);
    if (t == KIND_TWO_AXES)
        return (int)((uint32_t)Level(self, CCustomController_AssignedButton2(self, 0)) << 16
                     | (uint16_t)LevelDifference(self, 0));
    return 0;
}

/* @from 0x0433ec
   For two axes, the steering and the third level; else 0 and 0. */
void CCustomController_HandleAxes(CCustomController *self, int *x, int *y)
{
    if (CCustomController_AssignmentKind(self, 0) == KIND_TWO_AXES) {
        *y = Level(self, CCustomController_AssignedButton2(self, 0));
        *x = LevelDifference(self, 0);
        return;
    }
    *x = 0;
    *y = 0;
}

/* @from 0x043498
   How far the gas is pressed, when it has a level; else 0. */
int CCustomController_GasLevel(CCustomController *self)
{
    if (CCustomController_AssignmentKind(self, ACTION_GAS) != KIND_LEVEL)
        return 0;
    return Level(self, CCustomController_AssignedButton0(self, ACTION_GAS));
}

/* @from 0x0434f0
   How far the brake is pressed, when it has a level; else 0. */
int CCustomController_BrakeLevel(CCustomController *self)
{
    if (CCustomController_AssignmentKind(self, ACTION_BRAKE) != KIND_LEVEL)
        return 0;
    return Level(self, CCustomController_AssignedButton0(self, ACTION_BRAKE));
}

/* 1 for an input of pos in a set, else -1 for one of neg, else 0. */
static int Direction(int32_t set, int neg, int pos)
{
    if (set & pos)
        return 1;
    if (set & neg)
        return -1;
    return 0;
}

/* @from 0x043548 */
int CCustomController_DirectionHeld(CCustomController *self, int neg, int pos)
{
    return Direction(self->base.hold, neg, pos);
}

/* @from 0x04356c
   The direction held on action i: -1, 0 or 1 from two buttons, else the difference of two levels. */
int CCustomController_ActionDirectionHeld(CCustomController *self, int i)
{
    if (CCustomController_AssignmentKind(self, i) < KIND_LEVEL)
        return Direction(self->base.hold, CCustomController_AssignedButton0(self, i),
                         CCustomController_AssignedButton1(self, i));
    return LevelDifference(self, i);
}

/* Whether action i's button is in a set. */
static int ActionIn(CCustomController *self, int32_t set, int i)
{
    int b = CCustomController_AssignedButton0(self, i);

    if (CCustomController_AssignmentKind(self, i) >= KIND_LEVEL)
        b = Mask(b);
    return (set & b) != 0;
}

/* Which of action i's two buttons is in a set. */
static int ActionDirectionIn(CCustomController *self, int32_t set, int i)
{
    int neg = CCustomController_AssignedButton0(self, i);
    int pos = CCustomController_AssignedButton1(self, i);

    if (CCustomController_AssignmentKind(self, i) >= KIND_LEVEL) {
        neg = Mask(neg);
        pos = Mask(pos);
    }
    return Direction(set, neg, pos);
}

/* @from 0x04361c */
int CCustomController_ActionHeld(CCustomController *self, int i)
{
    return ActionIn(self, self->base.hold, i);
}

/* @from 0x0436ac */
int CCustomController_DirectionPressed(CCustomController *self, int neg, int pos)
{
    return Direction(self->base.trig, neg, pos);
}

/* @from 0x0436d0 */
int CCustomController_ActionDirectionPressed(CCustomController *self, int i)
{
    return ActionDirectionIn(self, self->base.trig, i);
}

/* @from 0x0437cc */
int CCustomController_ActionPressed(CCustomController *self, int i)
{
    return ActionIn(self, self->base.trig, i);
}

/* @from 0x04385c */
int CCustomController_DirectionRepeat(CCustomController *self, int neg, int pos)
{
    return Direction(self->base.repeat, neg, pos);
}

/* @from 0x043880 */
int CCustomController_ActionDirectionRepeat(CCustomController *self, int i)
{
    return ActionDirectionIn(self, self->base.repeat, i);
}

/* @from 0x04397c */
int CCustomController_ActionRepeat(CCustomController *self, int i)
{
    return ActionIn(self, self->base.repeat, i);
}

/* @from 0x043a0c
   The kind of action i's chosen assignment: 7 to 9 are plain buttons (1), 10 to 17 kind 0; 255 for
   none. */
int CCustomController_AssignmentKind(CCustomController *self, int i)
{
    if (self->base.mode > 0 || i >= 18)
        return KIND_NONE;
    return (int)(CCustomController_AssignmentKindWord(self, i) & 0xf);
}

/* @from 0x043aa0
   The same with its flags. */
uint32_t CCustomController_AssignmentKindWord(CCustomController *self, int i)
{
    if (self->base.mode > 0)
        return KIND_NONE;
    if (i < CONTROLLER_ACTIONS)
        return Chosen(self, i)->kind;
    if (i < 10)
        return 1;
    if (i < 18)
        return 0;
    return KIND_NONE;
}

/* @from 0x043b2c
   How many assignments action i offers: -1 while the pad has no layout, 1 from 7 on. */
int CCustomController_AssignmentCount(CCustomController *self, int i)
{
    if (self->base.mode > 0)
        return -1;
    if ((uint32_t)i < CONTROLLER_ACTIONS)
        return g_layoutTable[0][i].count;
    return 1;
}

/* @from 0x043b6c
   The first button of action i's chosen assignment, -1 for none. */
int CCustomController_AssignedButton0(CCustomController *self, int i)
{
    if (self->base.mode > 0 || i >= CONTROLLER_ACTIONS)
        return -1;
    return Chosen(self, i)->button0;
}

/* @from 0x043bd0
   The second. */
int CCustomController_AssignedButton1(CCustomController *self, int i)
{
    if (self->base.mode > 0 || i >= CONTROLLER_ACTIONS)
        return -1;
    return Chosen(self, i)->button1;
}

/* @from 0x043c34
   The third. */
int CCustomController_AssignedButton2(CCustomController *self, int i)
{
    if (self->base.mode > 0 || i >= CONTROLLER_ACTIONS)
        return -1;
    return Chosen(self, i)->button2;
}

/* @from 0x043c98
   Takes the chosen assignments back from buf. */
void CCustomController_RestoreChosen(CCustomController *self, uint8_t (*buf)[CONTROLLER_ACTIONS])
{
    int j;

    for (j = 0; j < CONTROLLER_ACTIONS; j++)
        self->sel[0][j] = buf[0][j];
    ShareDriveButtons(self);
}

/* @from 0x043ce0
   Saves the chosen assignments into buf. */
void CCustomController_SaveChosen(CCustomController *self, uint8_t (*buf)[CONTROLLER_ACTIONS])
{
    int j;

    for (j = 0; j < CONTROLLER_ACTIONS; j++)
        buf[0][j] = self->sel[0][j];
}

/* @from 0x043d2c
   Chooses every action's first assignment. */
void CCustomController_ResetLayout(CCustomController *self)
{
    CCustomController_ResetPending(self);
    CCustomController_CommitPending(self);
}

/* @from 0x043dd8
   The same. */
void CCustomController_ResetLayout2(CCustomController *self)
{
    CCustomController_ResetLayout(self);
}

/* @from 0x043e84
   Down just pressed with triangle and circle held. */
int CCustomController_ComboDownTriangleCircle(CCustomController *self)
{
    return CCustomController_Trig(self, 0x10) && CCustomController_Held(self, 0x400)
        && CCustomController_Held(self, 0x800);
}

/* @from 0x043eb8
   Up just pressed with triangle and circle held. */
int CCustomController_ComboUpTriangleCircle(CCustomController *self)
{
    return CCustomController_Trig(self, 0x4) && CCustomController_Held(self, 0x400)
        && CCustomController_Held(self, 0x800);
}

/* The hooks that do nothing. */
/* @from 0x043eec */
void CCustomController_UnusedPadHook(CCustomController *self) { (void)self; }
/* @from 0x043ef4 */
int CCustomController_UnusedPadZero1(CCustomController *self) { (void)self; return 0; }
/* @from 0x043efc */
int CCustomController_UnusedPadZero2(CCustomController *self) { (void)self; return 0; }
/* @from 0x043f04 */
int CCustomController_UnusedPadZero3(CCustomController *self) { (void)self; return 0; }
/* @from 0x043f0c */
int CCustomController_UnusedPadZero4(CCustomController *self) { (void)self; return 0; }
/* @from 0x043f14 */
int CCustomController_UnusedPadZero5(CCustomController *self) { (void)self; return 0; }
/* @from 0x043f1c */
int CCustomController_UnusedPadZero6(CCustomController *self) { (void)self; return 0; }
/* @from 0x043f24 */
int CCustomController_UnusedPadZero7(CCustomController *self) { (void)self; return 0; }
/* @from 0x043f2c */
int CCustomController_UnusedPadZero8(CCustomController *self) { (void)self; return 0; }
/* @from 0x043f34 */
int CCustomController_UnusedPadZero9(CCustomController *self) { (void)self; return 0; }
/* @from 0x043f3c */
int CCustomController_UnusedPadZero10(CCustomController *self) { (void)self; return 0; }
