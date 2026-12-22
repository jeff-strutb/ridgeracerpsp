/* Controller.h: Controller::CController: per input held, pressed, repeating and how strongly. */
#ifndef SYSTEM_CONTROLLER_H
#define SYSTEM_CONTROLLER_H

#include "rr/rr_types.h"

enum { CONTROLLER_INPUTS = 24 };        /* 14..17 are the stick's directions */

typedef struct CController CController;
typedef struct CControllerVtbl {
    void (*Open)(CController *self, int port, uint8_t delay, uint8_t rate);
    void (*Fini)(CController *self);
    void (*Delete)(CController *self);
    void (*Update)(CController *self);
} CControllerVtbl;
RR_SIZE32(CControllerVtbl, 0x10);

struct CController {
    const CControllerVtbl *vt;
    int8_t port;                        /* -1: not open */
    int8_t mode;
    int32_t hold;                       /* a bit per input */
    int32_t last;                       /* held the frame before */
    int32_t trig;                       /* newly pressed */
    int32_t repeat;                     /* newly pressed or repeating */
    int16_t level[CONTROLLER_INPUTS];   /* 0..255 */
    uint8_t timer[CONTROLLER_INPUTS];   /* until the next repeat */
    uint8_t delay, rate;
    int32_t setOnOpen100;
};
RR_SIZE32(CController, 0x68);
RR_OFF32(CController, level, 0x18);
RR_OFF32(CController, setOnOpen100, 0x64);
extern const CControllerVtbl g_CControllerVtbl;

void CController_Init(CController *self);
void CController_Open(CController *self, int port, uint8_t delay, uint8_t rate);
void CController_Fini(CController *self);
void CController_Delete(CController *self);
void CController_Update(CController *self);
void CController_ResetRepeatTimers(CController *self);
void CController_ResetRepeatTimer(CController *self, int i);
void CController_ReadPad(CController *self);
void CController_UpdateDigitalInput(CController *self, int mask, int i, int16_t v);
void CController_UpdateAnalogInput(CController *self, int mask, int i, int v, int dir, int boost);
void CController_Repeat(CController *self, int mask, int i);

int8_t GetPortReadMode(int8_t port, int8_t mode);
bool StartOrTrianglePressed(void);
int  CrossPressed(void);
int  ControllerReturnZero(void);
int  ControllerReturnOne(void);

extern int8_t g_portTable[4];           /* the port each controller is open on */
extern int8_t g_controllerOpenValue;
extern char g_controllerOpenBytes[2];

#endif
