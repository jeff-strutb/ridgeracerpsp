/* The custom pad controller (retail 0x0425b0 to 0x043f7c): the pad with a configurable button
   layout. The base CController (0x041d34 to 0x0425b0) keeps the buttons hold, newly pressed
   and repeating as masks, plus an analog level per button. The layout is a table per mode
   (g_layoutTable) of seven actions; each action offers a few assignments, each naming its kind and
   up to three button numbers (the button number to mask table is g_buttonMask). The controller
   keeps the chosen assignment of every action (row 0 of sel) and a pending choice being edited
   (row 1), and reads every action through its chosen assignment. The seven actions are, by
   the way the player input recorder (src/race/PlayerInputProxy.cpp) reads them: 0 handle,
   2 gas, 3 brake, 4 shift, 6 side brake (strings "DeviceHandle", "DeviceShift",
   "DeviceSideBrake"); the replay reads 5 as its view button. Held, pressed and repeat masks
   are the base class's: 4 up, 0x10 down, 0x20 left, 8 right, 0x800 circle, 0x1000 cross,
   0x2000 square, 0x400 triangle, and the stick's four directions 0x4000, 0x8000, 0x10000,
   0x20000 (the pad read in src/system/Controller.cpp). */

/* One assignment of an action: its kind (low four bits; under 2 a plain button mask follows,
   otherwise button numbers) and the buttons. */
struct Assign {
    unsigned int kind;
    int b0;
    int b1;
    int b2;
};

/* One action of a layout: how many assignments it offers, and the assignments. */
struct Action {
    int count;
    Assign *assign;
};

extern signed char g_portTable[];
extern Action *g_layoutTable[];
extern int g_buttonMask[];

namespace Controller {
class CController {
public:
    virtual void Open(int port, unsigned char a, unsigned char b);
    virtual ~CController() {}
    virtual void Update();

    int ActiveMode() { return g_portTable[port] != -1 ? mode : 3; }

    signed char port;
    signed char mode;
    int hold;
    int last;
    int trig;
    int repeat;
    unsigned short level[24];
    unsigned char timer[24];
    unsigned char delay;
    unsigned char rate;
    int m100;
};

class CCustomController : public CController {
public:
    virtual void Open(int port, unsigned char a, unsigned char b);
    int NextAssignment(int i);
    int PrevAssignment(int i);
    void LoadPending();
    void CommitPending();
    void ResetPending();
    int ChosenAssignment(int i);
    void ChooseAssignment(int mode, int i, int v);
    int SetPending(int i, int v);
    int CountClashes(unsigned char *out);
    void SetAllAssignments(int v);
    int HandleAssignment();
    int HeldCircleOrCross();
    int HeldSquareOrTriangle();
    int HeldHandle();
    int HeldHorizontal();
    int HeldVertical();
    int PressedCircleOrCross();
    int PressedSquareOrTriangle();
    int PressedCircleOrCross2();
    int PressedSquareOrTriangle2();
    int PressedHandle();
    int PressedHorizontal();
    int PressedVertical();
    int RepeatCircleOrCross();
    int RepeatSquareOrTriangle();
    int RepeatHorizontal();
    int RepeatVertical();
    int RepeatHandle();
    int HandleAnalog();
    void HandleAxes(int *x, int *y);
    int GasLevel();
    int BrakeLevel();
    int DirectionHeld(int neg, int pos);
    int ActionDirectionHeld(int i);
    int ActionHeld(int i);
    int DirectionPressed(int neg, int pos);
    int ActionDirectionPressed(int i);
    int ActionPressed(int i);
    int DirectionRepeat(int neg, int pos);
    int ActionDirectionRepeat(int i);
    int ActionRepeat(int i);
    int AssignmentKind(int i);
    unsigned int AssignmentKindWord(int i);
    int AssignmentCount(int i);
    int AssignedButton0(int i);
    int AssignedButton1(int i);
    int AssignedButton2(int i);
    void RestoreChosen(unsigned char (*buf)[7]);
    void SaveChosen(unsigned char (*buf)[7]);
    void ResetLayout();
    void ResetLayout2();
    int ComboDownTriangleCircle();
    int ComboUpTriangleCircle();
    void UnusedPadHook();
    int UnusedPadZero1();
    int UnusedPadZero2();
    int UnusedPadZero3();
    int UnusedPadZero4();
    int UnusedPadZero5();
    int UnusedPadZero6();
    int UnusedPadZero7();
    int UnusedPadZero8();
    int UnusedPadZero9();
    int UnusedPadZero10();

    int Held(int mask) { return hold & mask; }
    int Trig(int mask) { return trig & mask; }
    int Repeat(int mask) { return repeat & mask; }

    unsigned char sel[1][7];
    unsigned char tmp[7];
};
}

using namespace Controller;

static inline int Mask(int b)
{
    if ((unsigned int)b < 24)
        return g_buttonMask[b];
    return -1;
}

/* @implements 0x0425b0 us _ZN10Controller17CCustomController4OpenEihh
   WHAT IT DOES: Sets the pad up through the base class, then clears the chosen and the pending
   assignment of every action.
   HOW: calls the base Open, then stores zero over sel and tmp
   WAITS: no
   entry: this, port, repeat delay, repeat rate; exit: sel and tmp cleared */
void CCustomController::Open(int port, unsigned char a, unsigned char b)
{
    CController::Open(port, a, b);
    for (int i = 0; i < 1; i++)
        for (int j = 0; j < 7; j++)
            sel[i][j] = 0;
    for (int j = 0; j < 7; j++)
        tmp[j] = 0;
    sel[0][0] = 0;
    sel[0][1] = 0;
    sel[0][2] = 0;
    sel[0][3] = 0;
    sel[0][4] = 0;
    sel[0][5] = 0;
    sel[0][6] = 0;
}

/* @implements 0x042640 us _ZN10Controller17CCustomController14NextAssignmentEi
   WHAT IT DOES: Steps action i's pending assignment to the next one. Returns 1 when it is
   already the last.
   HOW: bumps tmp[i] unless it is already AssignmentCount(i)-1
   WAITS: no
   entry: this, action i; exit: 0 stepped, 1 at the end; tmp[i] written */
int CCustomController::NextAssignment(int i)
{
    if (tmp[i] < AssignmentCount(i) - 1) {
        tmp[i]++;
        return 0;
    }
    return 1;
}

/* @implements 0x042698 us _ZN10Controller17CCustomController14PrevAssignmentEi
   WHAT IT DOES: Steps action i's pending assignment to the previous one. Returns 1 when it is
   already the first.
   HOW: drops tmp[i] unless it is 0
   WAITS: no
   entry: this, action i; exit: 0 stepped, 1 at the first; tmp[i] written */
int CCustomController::PrevAssignment(int i)
{
    if (tmp[i] == 0)
        return 1;
    tmp[i]--;
    return 0;
}

/* @implements 0x0426c0 us _ZN10Controller17CCustomController11LoadPendingEv
   WHAT IT DOES: Copies the chosen assignments into the pending ones (when the pad has a
   layout).
   HOW: copies sel[mode] to tmp
   WAITS: no
   entry: this (mode, sel); exit: tmp written */
void CCustomController::LoadPending()
{
    if (ActiveMode() > 0)
        return;
    for (int j = 0; j < 7; j++)
        tmp[j] = sel[mode][j];
}

/* @implements 0x042730 us _ZN10Controller17CCustomController13CommitPendingEv
   WHAT IT DOES: Makes the pending assignments the chosen ones.
   HOW: copies tmp to sel[mode]
   WAITS: no
   entry: this (mode, tmp); exit: sel written */
void CCustomController::CommitPending()
{
    if (ActiveMode() > 0)
        return;
    for (int j = 0; j < 7; j++)
        sel[mode][j] = tmp[j];
}

/* @implements 0x0427a0 us _ZN10Controller17CCustomController12ResetPendingEv
   WHAT IT DOES: Clears the pending assignments, then (in mode 0) sets each action's pending
   assignment to the first.
   HOW: zeroes tmp, then SetPending(i, 0) for every action
   WAITS: no
   entry: this; exit: tmp written */
void CCustomController::ResetPending()
{
    for (int j = 0; j < 7; j++)
        tmp[j] = 0;
    if (ActiveMode() != 0)
        return;
    SetPending(0, 0);
    SetPending(1, 0);
    SetPending(2, 0);
    SetPending(3, 0);
    SetPending(4, 0);
    SetPending(5, 0);
    SetPending(6, 0);
    SetPending(6, 0);
}

/* @implements 0x042888 us _ZN10Controller17CCustomController16ChosenAssignmentEi
   WHAT IT DOES: Returns the chosen assignment of action i (-1 for no such action).
   HOW: reads sel[mode][i] for i < 7
   WAITS: no
   entry: this, action i; exit: assignment index, -1 for no such action */
int CCustomController::ChosenAssignment(int i)
{
    if (mode > 0)
        return 0;
    if ((unsigned int)i < 7)
        return sel[mode][i];
    return -1;
}

/* @implements 0x0428c0 us _ZN10Controller17CCustomController16ChooseAssignmentEiii
   WHAT IT DOES: Chooses assignment v for action i of the given mode's layout, if the action
   offers it.
   HOW: range checks v against the layout's assignment count
   WAITS: no
   entry: this, mode, action i, assignment v, g_layoutTable; exit: sel[mode][i] written */
void CCustomController::ChooseAssignment(int mode, int i, int v)
{
    if (mode > 0)
        return;
    if ((unsigned int)i < 8) {
        if (v < g_layoutTable[mode][i].count && v >= 0)
            sel[mode][i] = v;
    }
}

/* @implements 0x042924 us _ZN10Controller17CCustomController10SetPendingEii
   WHAT IT DOES: Sets action i's pending assignment to v if the action offers it. Returns 0 when
   set, 1 otherwise.
   HOW: range checks v against AssignmentCount
   WAITS: no
   entry: this, action i, assignment v; exit: 0 if tmp[i] set, else 1 */
int CCustomController::SetPending(int i, int v)
{
    if (ActiveMode() > 0)
        return 1;
    if ((unsigned int)i >= 8)
        return 1;
    if (v >= AssignmentCount(i))
        return 1;
    if (v < 0)
        return 1;
    tmp[i] = v;
    return 0;
}

/* @implements 0x0429c4 us _ZN10Controller17CCustomController12CountClashesEPh
   WHAT IT DOES: Counts the button clashes of the pending layout: for every pair of actions it
   compares their buttons (as masks for the kinds that use button numbers), counts each clash
   for both actions in out[] and returns the total. The chosen layout is left as it was, with
   the pending one applied.
   HOW: saves sel, commits the pending layout, compares every pair of actions' three buttons (as masks for kinds 2 and up), restores sel
   WAITS: no
   entry: this, out[7]; reads g_buttonMask; exit: total clashes, out[] counts per action */
int CCustomController::CountClashes(unsigned char *out)
{
    unsigned char save[1][7];
    int n;
    int i;

    if (ActiveMode() > 0)
        return 0;
    SaveChosen(save);
    CommitPending();
    n = 0;
    for (int j = 0; j < 7; j++)
        out[j] = 0;
    for (i = 0; i < 7; i++) {
        int a = AssignedButton0(i);
        int b = AssignedButton1(i);
        int c = AssignedButton2(i);
        if (AssignmentKind(i) >= 2) {
            a = Mask(a);
            b = Mask(b);
            c = Mask(c);
        }
        for (int k = 6; k > i; k--) {
            int a2 = AssignedButton0(k);
            int b2 = AssignedButton1(k);
            int c2 = AssignedButton2(k);
            if (AssignmentKind(k) >= 2) {
                a2 = Mask(a2);
                b2 = Mask(b2);
                c2 = Mask(c2);
            }
            if (a != -1) {
                if (a == a2) { n++; out[i]++; out[k]++; }
                if (a == b2) { n++; out[i]++; out[k]++; }
                if (a == c2) { n++; out[i]++; out[k]++; }
            }
            if (b != -1) {
                if (b == a2) { n++; out[i]++; out[k]++; }
                if (b == b2) { n++; out[i]++; out[k]++; }
                if (b == c2) { n++; out[i]++; out[k]++; }
            }
            if (c != -1) {
                if (c == a2) { n++; out[i]++; out[k]++; }
                if (c == b2) { n++; out[i]++; out[k]++; }
                if (c == c2) { n++; out[i]++; out[k]++; }
            }
        }
    }
    RestoreChosen(save);
    CommitPending();
    return n;
}

/* @implements 0x042e1c us _ZN10Controller17CCustomController17SetAllAssignmentsEi
   WHAT IT DOES: Resets the pending layout, sets every action's pending assignment to v and
   applies it.
   HOW: ResetPending, SetPending every action to v, CommitPending
   WAITS: no
   entry: this, assignment v; exit: tmp and sel written */
void CCustomController::SetAllAssignments(int v)
{
    ResetPending();
    SetPending(0, v);
    SetPending(1, v);
    SetPending(2, v);
    SetPending(3, v);
    SetPending(4, v);
    SetPending(5, v);
    SetPending(6, v);
    SetPending(6, v);
    CommitPending();
}

/* @implements 0x042ed4 us _ZN10Controller17CCustomController16HandleAssignmentEv
   WHAT IT DOES: Returns the chosen assignment of the first action.
   HOW: ChosenAssignment(0)
   WAITS: no
   entry: this; exit: assignment index */
int CCustomController::HandleAssignment()
{
    return ChosenAssignment(0);
}

/* @implements 0x042ef0 us _ZN10Controller17CCustomController17HeldCircleOrCrossEv
   WHAT IT DOES: Whether button 0x800 or 0x1000 is hold.
   HOW: Held mask test on bits 0x800 and 0x1000
   WAITS: no
   entry: this (hold); exit: nonzero if held */
int CCustomController::HeldCircleOrCross()
{
    return Held(0x800) || Held(0x1000);
}

/* @implements 0x042f18 us _ZN10Controller17CCustomController20HeldSquareOrTriangleEv
   WHAT IT DOES: Whether button 0x2000 or 0x400 is hold.
   HOW: Held mask test on bits 0x2000 and 0x400
   WAITS: no
   entry: this (hold); exit: nonzero if held */
int CCustomController::HeldSquareOrTriangle()
{
    return Held(0x2000) || Held(0x400);
}

/* @implements 0x042f40 us _ZN10Controller17CCustomController10HeldHandleEv
   WHAT IT DOES: The steering of action 0, scaled by 255 when given by buttons; otherwise that
   of action 1.
   HOW: ActionDirectionHeld(0) times 255 when nonzero, else ActionDirectionHeld(1)
   WAITS: no
   entry: this; exit: handle value */
int CCustomController::HeldHandle()
{
    int v = ActionDirectionHeld(0);
    if (v)
        return v * 255;
    return ActionDirectionHeld(1);
}

/* @implements 0x042f90 us _ZN10Controller17CCustomController14HeldHorizontalEv
   WHAT IT DOES: The left/right direction hold on the pad (directional buttons or 0x4000/0x8000
   buttons).
   HOW: DirectionHeld on the d-pad pair plus the stick pair
   WAITS: no
   entry: this (hold); exit: -1, 0 or 1 (sum of both) */
int CCustomController::HeldHorizontal()
{
    int v = DirectionHeld(32, 8);
    v += DirectionHeld(0x4000, 0x8000);
    return v;
}

/* @implements 0x042fe0 us _ZN10Controller17CCustomController12HeldVerticalEv
   WHAT IT DOES: The up/down direction hold on the pad.
   HOW: DirectionHeld on the d-pad pair plus the stick pair
   WAITS: no
   entry: this (hold); exit: sum of the up/down directions */
int CCustomController::HeldVertical()
{
    int v = DirectionHeld(16, 4);
    v += DirectionHeld(0x20000, 0x10000);
    return v;
}

/* @implements 0x043030 us _ZN10Controller17CCustomController20PressedCircleOrCrossEv
   WHAT IT DOES: Whether button 0x800 or 0x1000 was just pressed.
   HOW: Trig mask test on bits 0x800 and 0x1000
   WAITS: no
   entry: this (trig); exit: nonzero if pressed */
int CCustomController::PressedCircleOrCross()
{
    return Trig(0x800) || Trig(0x1000);
}

/* @implements 0x043058 us _ZN10Controller17CCustomController23PressedSquareOrTriangleEv
   WHAT IT DOES: Whether button 0x2000 or 0x400 was just pressed.
   HOW: Trig mask test on bits 0x2000 and 0x400
   WAITS: no
   entry: this (trig); exit: nonzero if pressed */
int CCustomController::PressedSquareOrTriangle()
{
    return Trig(0x2000) || Trig(0x400);
}

/* @implements 0x043080 us _ZN10Controller17CCustomController21PressedCircleOrCross2Ev
   WHAT IT DOES: Whether button 0x800 or 0x1000 was just pressed.
   HOW: same code as 0x043030
   WAITS: no
   entry: this (trig); exit: nonzero if pressed */
int CCustomController::PressedCircleOrCross2()
{
    return Trig(0x800) || Trig(0x1000);
}

/* @implements 0x0430a8 us _ZN10Controller17CCustomController24PressedSquareOrTriangle2Ev
   WHAT IT DOES: Whether button 0x2000 or 0x400 was just pressed.
   HOW: same code as 0x043058
   WAITS: no
   entry: this (trig); exit: nonzero if pressed */
int CCustomController::PressedSquareOrTriangle2()
{
    return Trig(0x2000) || Trig(0x400);
}

/* @implements 0x0430d0 us _ZN10Controller17CCustomController13PressedHandleEv
   WHAT IT DOES: The direction just pressed on action 0, or else on action 1.
   HOW: ActionDirectionPressed(0), else (1)
   WAITS: no
   entry: this; exit: -1, 0 or 1 */
int CCustomController::PressedHandle()
{
    int v = ActionDirectionPressed(0);
    if (v)
        return v;
    return ActionDirectionPressed(1);
}

/* @implements 0x04311c us _ZN10Controller17CCustomController17PressedHorizontalEv
   WHAT IT DOES: The left/right direction just pressed.
   HOW: DirectionPressed on the d-pad pair plus the stick pair
   WAITS: no
   entry: this (trig); exit: sum of the left/right directions */
int CCustomController::PressedHorizontal()
{
    int v = DirectionPressed(32, 8);
    v += DirectionPressed(0x4000, 0x8000);
    return v;
}

/* @implements 0x04316c us _ZN10Controller17CCustomController15PressedVerticalEv
   WHAT IT DOES: The up/down direction just pressed.
   HOW: DirectionPressed on the d-pad pair plus the stick pair
   WAITS: no
   entry: this (trig); exit: sum of the up/down directions */
int CCustomController::PressedVertical()
{
    int v = DirectionPressed(16, 4);
    v += DirectionPressed(0x20000, 0x10000);
    return v;
}

/* @implements 0x0431bc us _ZN10Controller17CCustomController19RepeatCircleOrCrossEv
   WHAT IT DOES: Whether button 0x800 or 0x1000 repeats.
   HOW: Repeat mask test on bits 0x800 and 0x1000
   WAITS: no
   entry: this (repeat); exit: nonzero if repeating */
int CCustomController::RepeatCircleOrCross()
{
    return Repeat(0x800) || Repeat(0x1000);
}

/* @implements 0x0431e4 us _ZN10Controller17CCustomController22RepeatSquareOrTriangleEv
   WHAT IT DOES: Whether button 0x2000 or 0x400 repeats.
   HOW: Repeat mask test on bits 0x2000 and 0x400
   WAITS: no
   entry: this (repeat); exit: nonzero if repeating */
int CCustomController::RepeatSquareOrTriangle()
{
    return Repeat(0x2000) || Repeat(0x400);
}

/* @implements 0x04320c us _ZN10Controller17CCustomController16RepeatHorizontalEv
   WHAT IT DOES: The left/right direction repeating.
   HOW: DirectionRepeat on the d-pad pair plus the stick pair
   WAITS: no
   entry: this (repeat); exit: sum of the left/right directions */
int CCustomController::RepeatHorizontal()
{
    int v = DirectionRepeat(32, 8);
    v += DirectionRepeat(0x4000, 0x8000);
    return v;
}

/* @implements 0x04325c us _ZN10Controller17CCustomController14RepeatVerticalEv
   WHAT IT DOES: The up/down direction repeating.
   HOW: DirectionRepeat on the d-pad pair plus the stick pair
   WAITS: no
   entry: this (repeat); exit: sum of the up/down directions */
int CCustomController::RepeatVertical()
{
    int v = DirectionRepeat(16, 4);
    v += DirectionRepeat(0x20000, 0x10000);
    return v;
}

/* @implements 0x0432ac us _ZN10Controller17CCustomController12RepeatHandleEv
   WHAT IT DOES: The direction repeating on action 0, or else on action 1.
   HOW: ActionDirectionRepeat(0), else (1)
   WAITS: no
   entry: this; exit: -1, 0 or 1 */
int CCustomController::RepeatHandle()
{
    int v = ActionDirectionRepeat(0);
    if (v)
        return v;
    return ActionDirectionRepeat(1);
}

/* @implements 0x0432f8 us _ZN10Controller17CCustomController12HandleAnalogEv
   WHAT IT DOES: The analog steering of action 0: for an axis kind (3, 4) the difference of its
   two buttons' levels; for kind 5 also the third level in the high half.
   HOW: reads the levels of the handle assignment's buttons by kind
   WAITS: no
   entry: this (level); exit: level difference, kind 5 with the third level in the high half, 0 for other kinds */
int CCustomController::HandleAnalog()
{
    int t = AssignmentKind(0);
    if (t == 3 || t == 4) {
        int r = level[AssignedButton1(0)];
        r -= level[AssignedButton0(0)];
        return r;
    }
    if (t == 5) {
        int hi = level[AssignedButton2(0)];
        int r = level[AssignedButton1(0)];
        r -= level[AssignedButton0(0)];
        return (hi << 16) | (r & 0xffff);
    }
    return 0;
}

/* @implements 0x0433ec us _ZN10Controller17CCustomController10HandleAxesEPiS1_
   WHAT IT DOES: For an action 0 of kind 5, its steering (difference of two levels) and its third
   level; zero for both otherwise.
   HOW: for kind 5 reads the two levels, else zero
   WAITS: no
   entry: this, x, y out; exit: *x, *y written */
void CCustomController::HandleAxes(int *x, int *y)
{
    if (AssignmentKind(0) == 5) {
        *y = level[AssignedButton2(0)];
        int v = level[AssignedButton1(0)];
        v -= level[AssignedButton0(0)];
        *x = v;
        return;
    }
    *x = 0;
    *y = 0;
}

/* @implements 0x043498 us _ZN10Controller17CCustomController8GasLevelEv
   WHAT IT DOES: The analog level of action 2 when it is of kind 2, else 0.
   HOW: AssignmentKind(2) is 2: level of its first button
   WAITS: no
   entry: this (level); exit: level or 0 */
int CCustomController::GasLevel()
{
    int r = 0;
    if (AssignmentKind(2) == 2)
        r = level[AssignedButton0(2)];
    return r;
}

/* @implements 0x0434f0 us _ZN10Controller17CCustomController10BrakeLevelEv
   WHAT IT DOES: The analog level of action 3 when it is of kind 2, else 0.
   HOW: AssignmentKind(3) is 2: level of its first button
   WAITS: no
   entry: this (level); exit: level or 0 */
int CCustomController::BrakeLevel()
{
    int r = 0;
    if (AssignmentKind(3) == 2)
        r = level[AssignedButton0(3)];
    return r;
}

/* @implements 0x043548 us _ZN10Controller17CCustomController13DirectionHeldEii
   WHAT IT DOES: 1 while a pos button is hold, else -1 while a neg button is hold, else 0.
   HOW: tests hold against pos then neg
   WAITS: no
   entry: this (hold), neg mask, pos mask; exit: 1, -1 or 0 */
int CCustomController::DirectionHeld(int neg, int pos)
{
    if (hold & pos)
        return 1;
    if (hold & neg)
        return -1;
    return 0;
}

/* @implements 0x04356c us _ZN10Controller17CCustomController19ActionDirectionHeldEi
   WHAT IT DOES: The direction hold on action i: for button kinds 1, -1 or 0 from its two
   buttons; otherwise the difference of the two analog levels.
   HOW: kinds 0 and 1: hold against the second then the first button; otherwise analog level difference
   WAITS: no
   entry: this, action i; exit: -1, 0, 1 or the level difference */
int CCustomController::ActionDirectionHeld(int i)
{
    if (AssignmentKind(i) < 2) {
        if (hold & AssignedButton1(i))
            return 1;
        if (hold & AssignedButton0(i))
            return -1;
        return 0;
    }
    int v = level[AssignedButton1(i)];
    v -= level[AssignedButton0(i)];
    return v;
}

/* @implements 0x04361c us _ZN10Controller17CCustomController10ActionHeldEi
   WHAT IT DOES: Whether action i's button is hold.
   HOW: kind 0 and 1 test hold against the button, otherwise against its mask
   WAITS: no
   entry: this, action i; reads g_buttonMask; exit: 0 or 1 */
int CCustomController::ActionHeld(int i)
{
    if (AssignmentKind(i) < 2)
        return (hold & AssignedButton0(i)) != 0;
    return (hold & Mask(AssignedButton0(i))) != 0;
}

/* @implements 0x0436ac us _ZN10Controller17CCustomController16DirectionPressedEii
   WHAT IT DOES: 1 when a pos button was just pressed, else -1 for a neg button, else 0.
   HOW: tests trig against pos then neg
   WAITS: no
   entry: this (trig), neg, pos; exit: 1, -1 or 0 */
int CCustomController::DirectionPressed(int neg, int pos)
{
    if (trig & pos)
        return 1;
    if (trig & neg)
        return -1;
    return 0;
}

/* @implements 0x0436d0 us _ZN10Controller17CCustomController22ActionDirectionPressedEi
   WHAT IT DOES: The direction just pressed on action i.
   HOW: as ActionDirectionHeld but on trig and masks
   WAITS: no
   entry: this, action i; exit: 1, -1 or 0 */
int CCustomController::ActionDirectionPressed(int i)
{
    if (AssignmentKind(i) < 2) {
        if (trig & AssignedButton1(i))
            return 1;
        if (trig & AssignedButton0(i))
            return -1;
        return 0;
    }
    if (trig & Mask(AssignedButton1(i)))
        return 1;
    if (trig & Mask(AssignedButton0(i)))
        return -1;
    return 0;
}

/* @implements 0x0437cc us _ZN10Controller17CCustomController13ActionPressedEi
   WHAT IT DOES: Whether action i's button was just pressed.
   HOW: kinds 0 and 1 test trig against the button, otherwise its mask
   WAITS: no
   entry: this, action i; exit: 0 or 1 */
int CCustomController::ActionPressed(int i)
{
    if (AssignmentKind(i) < 2)
        return (trig & AssignedButton0(i)) != 0;
    return (trig & Mask(AssignedButton0(i))) != 0;
}

/* @implements 0x04385c us _ZN10Controller17CCustomController15DirectionRepeatEii
   WHAT IT DOES: 1 when a pos button repeats, else -1 for a neg button, else 0.
   HOW: tests repeat against pos then neg
   WAITS: no
   entry: this (repeat), neg, pos; exit: 1, -1 or 0 */
int CCustomController::DirectionRepeat(int neg, int pos)
{
    if (repeat & pos)
        return 1;
    if (repeat & neg)
        return -1;
    return 0;
}

/* @implements 0x043880 us _ZN10Controller17CCustomController21ActionDirectionRepeatEi
   WHAT IT DOES: The direction repeating on action i.
   HOW: as ActionDirectionHeld but on repeat and masks
   WAITS: no
   entry: this, action i; exit: 1, -1 or 0 */
int CCustomController::ActionDirectionRepeat(int i)
{
    if (AssignmentKind(i) < 2) {
        if (repeat & AssignedButton1(i))
            return 1;
        if (repeat & AssignedButton0(i))
            return -1;
        return 0;
    }
    if (repeat & Mask(AssignedButton1(i)))
        return 1;
    if (repeat & Mask(AssignedButton0(i)))
        return -1;
    return 0;
}

/* @implements 0x04397c us _ZN10Controller17CCustomController12ActionRepeatEi
   WHAT IT DOES: Whether action i's button repeats.
   HOW: kinds 0 and 1 test repeat against the button, otherwise its mask
   WAITS: no
   entry: this, action i; exit: 0 or 1 */
int CCustomController::ActionRepeat(int i)
{
    if (AssignmentKind(i) < 2)
        return (repeat & AssignedButton0(i)) != 0;
    return (repeat & Mask(AssignedButton0(i))) != 0;
}

/* @implements 0x043a0c us _ZN10Controller17CCustomController14AssignmentKindEi
   WHAT IT DOES: The kind of action i's chosen assignment: actions 7 to 9 are plain buttons (1),
   10 to 17 kind 0; 255 for none. The kind defaults to 0 after the mode test (retail's
   `move v0,zero` in the i < 7 branch slot, reused by the 10..17 path).
   HOW: reads the kind word of the chosen assignment from g_layoutTable and masks the low four bits
   WAITS: no
   entry: this, action i; exit: kind, 255 for none */
int CCustomController::AssignmentKind(int i)
{
    unsigned int k;
    if (mode > 0)
        return 255;
    k = 0;
    if (i < 7)
        k = g_layoutTable[mode][i].assign[ChosenAssignment(i)].kind;
    else if (i < 10)
        k = 1;
    else if (i >= 18)
        return 255;
    return k & 0xf;
}

/* @implements 0x043aa0 us _ZN10Controller17CCustomController18AssignmentKindWordEi
   WHAT IT DOES: The kind word of action i's chosen assignment, with its flags.
   HOW: as AssignmentKind without the mask
   WAITS: no
   entry: this, action i; exit: kind word, 255 for none */
unsigned int CCustomController::AssignmentKindWord(int i)
{
    unsigned int k;
    if (mode > 0)
        return 255;
    if (i < 7)
        k = g_layoutTable[mode][i].assign[ChosenAssignment(i)].kind;
    else if (i < 10)
        k = 1;
    else if (i < 18)
        k = 0;
    else
        return 255;
    return k;
}

/* @implements 0x043b2c us _ZN10Controller17CCustomController15AssignmentCountEi
   WHAT IT DOES: How many assignments action i offers.
   HOW: reads the count from g_layoutTable
   WAITS: no
   entry: this, action i; exit: count, -1 outside mode 0, 1 for i >= 7 */
int CCustomController::AssignmentCount(int i)
{
    if (mode > 0)
        return -1;
    if ((unsigned int)i < 7)
        return g_layoutTable[mode][i].count;
    return 1;
}

/* @implements 0x043b6c us _ZN10Controller17CCustomController15AssignedButton0Ei
   WHAT IT DOES: The first button of action i's chosen assignment.
   HOW: reads b0 of the chosen assignment
   WAITS: no
   entry: this, action i; exit: button, -1 if none */
int CCustomController::AssignedButton0(int i)
{
    if (mode > 0)
        return -1;
    if (i < 7)
        return g_layoutTable[mode][i].assign[ChosenAssignment(i)].b0;
    return -1;
}

/* @implements 0x043bd0 us _ZN10Controller17CCustomController15AssignedButton1Ei
   WHAT IT DOES: The second button of action i's chosen assignment.
   HOW: reads b1 of the chosen assignment
   WAITS: no
   entry: this, action i; exit: button, -1 if none */
int CCustomController::AssignedButton1(int i)
{
    if (mode > 0)
        return -1;
    if (i < 7)
        return g_layoutTable[mode][i].assign[ChosenAssignment(i)].b1;
    return -1;
}

/* @implements 0x043c34 us _ZN10Controller17CCustomController15AssignedButton2Ei
   WHAT IT DOES: The third button of action i's chosen assignment.
   HOW: reads b2 of the chosen assignment
   WAITS: no
   entry: this, action i; exit: button, -1 if none */
int CCustomController::AssignedButton2(int i)
{
    if (mode > 0)
        return -1;
    if (i < 7)
        return g_layoutTable[mode][i].assign[ChosenAssignment(i)].b2;
    return -1;
}

/* @implements 0x043c98 us _ZN10Controller17CCustomController13RestoreChosenEPA7_h
   WHAT IT DOES: Restores the chosen assignments from buf.
   HOW: copies buf into sel
   WAITS: no
   entry: this, buf; exit: sel written */
void CCustomController::RestoreChosen(unsigned char (*buf)[7])
{
    for (int i = 0; i < 1; i++)
        for (int j = 0; j < 7; j++)
            sel[i][j] = buf[i][j];
}

/* @implements 0x043ce0 us _ZN10Controller17CCustomController10SaveChosenEPA7_h
   WHAT IT DOES: Saves the chosen assignments into buf.
   HOW: copies sel into buf
   WAITS: no
   entry: this, buf; exit: buf written */
void CCustomController::SaveChosen(unsigned char (*buf)[7])
{
    for (int i = 0; i < 1; i++)
        for (int j = 0; j < 7; j++)
            buf[i][j] = sel[i][j];
}

/* @implements 0x043d2c us _ZN10Controller17CCustomController11ResetLayoutEv
   WHAT IT DOES: Resets the layout to every action's first assignment.
   HOW: ResetPending, SetPending every action to 0, CommitPending
   WAITS: no
   entry: this; exit: tmp and sel written */
void CCustomController::ResetLayout()
{
    ResetPending();
    SetPending(0, 0);
    SetPending(1, 0);
    SetPending(2, 0);
    SetPending(3, 0);
    SetPending(4, 0);
    SetPending(5, 0);
    SetPending(6, 0);
    SetPending(6, 0);
    CommitPending();
}

/* @implements 0x043dd8 us _ZN10Controller17CCustomController12ResetLayout2Ev
   WHAT IT DOES: The same reset as ResetLayout.
   HOW: same code as ResetLayout
   WAITS: no
   entry: this; exit: tmp and sel written */
void CCustomController::ResetLayout2()
{
    ResetPending();
    SetPending(0, 0);
    SetPending(1, 0);
    SetPending(2, 0);
    SetPending(3, 0);
    SetPending(4, 0);
    SetPending(5, 0);
    SetPending(6, 0);
    SetPending(6, 0);
    CommitPending();
}

/* @implements 0x043e84 us _ZN10Controller17CCustomController23ComboDownTriangleCircleEv
   WHAT IT DOES: Whether button 0x10 was just pressed while 0x400 and 0x800 are hold.
   HOW: Trig on down and Held on triangle and circle
   WAITS: no
   entry: this; exit: nonzero if the combination was just made */
int CCustomController::ComboDownTriangleCircle()
{
    return Trig(0x10) && Held(0x400) && Held(0x800);
}

/* @implements 0x043eb8 us _ZN10Controller17CCustomController21ComboUpTriangleCircleEv
   WHAT IT DOES: Whether button 4 was just pressed while 0x400 and 0x800 are hold.
   HOW: Trig on up and Held on triangle and circle
   WAITS: no
   entry: this; exit: nonzero if the combination was just made */
int CCustomController::ComboUpTriangleCircle()
{
    return Trig(4) && Held(0x400) && Held(0x800);
}

/* @implements 0x043eec us _ZN10Controller17CCustomController13UnusedPadHookEv
   WHAT IT DOES: Nothing. */
void CCustomController::UnusedPadHook() {}

/* @implements 0x043ef4 us _ZN10Controller17CCustomController14UnusedPadZero1Ev
   WHAT IT DOES: Returns 0. */
int CCustomController::UnusedPadZero1() { return 0; }

/* @implements 0x043efc us _ZN10Controller17CCustomController14UnusedPadZero2Ev
   WHAT IT DOES: Returns 0. */
int CCustomController::UnusedPadZero2() { return 0; }

/* @implements 0x043f04 us _ZN10Controller17CCustomController14UnusedPadZero3Ev
   WHAT IT DOES: Returns 0. */
int CCustomController::UnusedPadZero3() { return 0; }

/* @implements 0x043f0c us _ZN10Controller17CCustomController14UnusedPadZero4Ev
   WHAT IT DOES: Returns 0. */
int CCustomController::UnusedPadZero4() { return 0; }

/* @implements 0x043f14 us _ZN10Controller17CCustomController14UnusedPadZero5Ev
   WHAT IT DOES: Returns 0. */
int CCustomController::UnusedPadZero5() { return 0; }

/* @implements 0x043f1c us _ZN10Controller17CCustomController14UnusedPadZero6Ev
   WHAT IT DOES: Returns 0. */
int CCustomController::UnusedPadZero6() { return 0; }

/* @implements 0x043f24 us _ZN10Controller17CCustomController14UnusedPadZero7Ev
   WHAT IT DOES: Returns 0. */
int CCustomController::UnusedPadZero7() { return 0; }

/* @implements 0x043f2c us _ZN10Controller17CCustomController14UnusedPadZero8Ev
   WHAT IT DOES: Returns 0. */
int CCustomController::UnusedPadZero8() { return 0; }

/* @implements 0x043f34 us _ZN10Controller17CCustomController14UnusedPadZero9Ev
   WHAT IT DOES: Returns 0. */
int CCustomController::UnusedPadZero9() { return 0; }

/* @implements 0x043f3c us _ZN10Controller17CCustomController15UnusedPadZero10Ev
   WHAT IT DOES: Returns 0. */
int CCustomController::UnusedPadZero10() { return 0; }

/* The implicit destructor, emitted out of line for the vtable.
   @implements 0x043f44 us _ZN10Controller17CCustomControllerD1Ev
   WHAT IT DOES: Destroys the controller (the base destructor stores the base vtable).
   @implements 0x043f54 us _ZN10Controller17CCustomControllerD0Ev
   WHAT IT DOES: Destroys the controller and frees it. */
