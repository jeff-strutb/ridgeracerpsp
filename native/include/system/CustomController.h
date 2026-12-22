/* CustomController.h: Controller::CCustomController: the controller with the player's assignment of
 * buttons to the game's seven actions. */
#ifndef SYSTEM_CUSTOMCONTROLLER_H
#define SYSTEM_CUSTOMCONTROLLER_H

#include "system/Controller.h"

enum { CONTROLLER_ACTIONS = 7 };

/* One way to do an action: up to three buttons (numbers for g_buttonMask). */
typedef struct Assign {
    uint32_t kind;
    int32_t button0, button1, button2;
} Assign;
RR_SIZE32(Assign, 0x10);
/* An action and the ways to choose from. */
typedef struct Action {
    int32_t count;
    const Assign *assign;
} Action;
RR_SIZE32(Action, 0x8);
/* The one layout: five ways to choose from for every action. */
extern const Assign g_layoutAssigns[CONTROLLER_ACTIONS][5] RR_DATA(0x1d5b08);
extern const Action g_layoutActions[CONTROLLER_ACTIONS] RR_DATA(0x1d5d38);
extern const Action *const g_layoutTable[1] RR_DATA(0x1d5d70);  /* CONTROLLER_ACTIONS actions each */
extern const int32_t g_buttonMask[24] RR_DATA(0x1d1ca4);

typedef struct CCustomController {
    CController base;
    uint8_t sel[1][CONTROLLER_ACTIONS]; /* the way chosen for each action */
    uint8_t tmp[CONTROLLER_ACTIONS];    /* what the option menu is changing */
} CCustomController;
RR_SIZE32(CCustomController, 0x78);
RR_OFF32(CCustomController, sel, 0x68);
extern const CControllerVtbl g_CCustomControllerVtbl;

extern CCustomController g_pad[1];      /* defined in MainLoopJob.c */

void CCustomController_Init(CCustomController *self);
void CCustomController_Fini(CCustomController *self);
void CCustomController_Delete(CCustomController *self);
void CCustomController_Open(CCustomController *self, int port, uint8_t delay, uint8_t rate);

int  CCustomController_NextAssignment(CCustomController *self, int i);
int  CCustomController_PrevAssignment(CCustomController *self, int i);
void CCustomController_LoadPending(CCustomController *self);
void CCustomController_CommitPending(CCustomController *self);
void CCustomController_ResetPending(CCustomController *self);
int  CCustomController_ChosenAssignment(CCustomController *self, int i);
void CCustomController_ChooseAssignment(CCustomController *self, int mode, int i, int v);
int  CCustomController_SetPending(CCustomController *self, int i, int v);
int  CCustomController_CountClashes(CCustomController *self, uint8_t *out);
void CCustomController_SetAllAssignments(CCustomController *self, int v);
int  CCustomController_HandleAssignment(CCustomController *self);

int  CCustomController_HeldCircleOrCross(CCustomController *self);
int  CCustomController_HeldSquareOrTriangle(CCustomController *self);
int  CCustomController_HeldHandle(CCustomController *self);
int  CCustomController_HeldHorizontal(CCustomController *self);
int  CCustomController_HeldVertical(CCustomController *self);
int  CCustomController_PressedCircleOrCross(CCustomController *self);
int  CCustomController_PressedSquareOrTriangle(CCustomController *self);
int  CCustomController_PressedCircleOrCross2(CCustomController *self);
int  CCustomController_PressedSquareOrTriangle2(CCustomController *self);
int  CCustomController_PressedHandle(CCustomController *self);
int  CCustomController_PressedHorizontal(CCustomController *self);
int  CCustomController_PressedVertical(CCustomController *self);
int  CCustomController_RepeatCircleOrCross(CCustomController *self);
int  CCustomController_RepeatSquareOrTriangle(CCustomController *self);
int  CCustomController_RepeatHorizontal(CCustomController *self);
int  CCustomController_RepeatVertical(CCustomController *self);
int  CCustomController_RepeatHandle(CCustomController *self);

int  CCustomController_HandleAnalog(CCustomController *self);
void CCustomController_HandleAxes(CCustomController *self, int *x, int *y);
int  CCustomController_GasLevel(CCustomController *self);
int  CCustomController_BrakeLevel(CCustomController *self);

/* -1, 0 or 1 from two inputs, or from an action's; and an action's own state. */
int  CCustomController_DirectionHeld(CCustomController *self, int neg, int pos);
int  CCustomController_DirectionPressed(CCustomController *self, int neg, int pos);
int  CCustomController_DirectionRepeat(CCustomController *self, int neg, int pos);
int  CCustomController_ActionDirectionHeld(CCustomController *self, int i);
int  CCustomController_ActionDirectionPressed(CCustomController *self, int i);
int  CCustomController_ActionDirectionRepeat(CCustomController *self, int i);
int  CCustomController_ActionHeld(CCustomController *self, int i);
int  CCustomController_ActionPressed(CCustomController *self, int i);
int  CCustomController_ActionRepeat(CCustomController *self, int i);

int  CCustomController_AssignmentKind(CCustomController *self, int i);
uint32_t CCustomController_AssignmentKindWord(CCustomController *self, int i);
int  CCustomController_AssignmentCount(CCustomController *self, int i);
int  CCustomController_AssignedButton0(CCustomController *self, int i);
int  CCustomController_AssignedButton1(CCustomController *self, int i);
int  CCustomController_AssignedButton2(CCustomController *self, int i);
void CCustomController_RestoreChosen(CCustomController *self, uint8_t (*buf)[CONTROLLER_ACTIONS]);
void CCustomController_SaveChosen(CCustomController *self, uint8_t (*buf)[CONTROLLER_ACTIONS]);
void CCustomController_ResetLayout(CCustomController *self);
void CCustomController_ResetLayout2(CCustomController *self);
int  CCustomController_ComboDownTriangleCircle(CCustomController *self);
int  CCustomController_ComboUpTriangleCircle(CCustomController *self);

/* Hooks that do nothing; the numbered ones return 0. */
void CCustomController_UnusedPadHook(CCustomController *self);
int  CCustomController_UnusedPadZero1(CCustomController *self);
int  CCustomController_UnusedPadZero2(CCustomController *self);
int  CCustomController_UnusedPadZero3(CCustomController *self);
int  CCustomController_UnusedPadZero4(CCustomController *self);
int  CCustomController_UnusedPadZero5(CCustomController *self);
int  CCustomController_UnusedPadZero6(CCustomController *self);
int  CCustomController_UnusedPadZero7(CCustomController *self);
int  CCustomController_UnusedPadZero8(CCustomController *self);
int  CCustomController_UnusedPadZero9(CCustomController *self);
int  CCustomController_UnusedPadZero10(CCustomController *self);

/* Inline in the original: the inputs of the mask. */
static inline int CCustomController_Held(const CCustomController *c, int mask)   { return c->base.hold & mask; }
static inline int CCustomController_Trig(const CCustomController *c, int mask)   { return c->base.trig & mask; }
static inline int CCustomController_Repeat(const CCustomController *c, int mask) { return c->base.repeat & mask; }

#endif
