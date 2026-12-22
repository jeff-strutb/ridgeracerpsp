/* AdhocControl.h: CAdhocControl: bringing the wireless link up and down, step by step. */
#ifndef SYSTEM_ADHOCCONTROL_H
#define SYSTEM_ADHOCCONTROL_H

#include "rr/rr_types.h"

typedef enum AdhocState {
    ADHOC_DOWN, ADHOC_INITIALISED, ADHOC_SCANNING, ADHOC_SCANNED, ADHOC_CONNECTING, ADHOC_CONNECTED,
    ADHOC_DISCONNECTING, ADHOC_DISCONNECTED, ADHOC_FAILED, ADHOC_FAILED_DISCONNECTING,
    ADHOC_FAILED_DISCONNECTED, ADHOC_ERROR
} AdhocState;

/* The game's id on the network: only consoles with the same one see each other. */
typedef struct AdhocId {
    int32_t type;
    char product[9];
} AdhocId;
RR_SIZE32(AdhocId, 0x10);
extern AdhocId g_adhocId;                               /* filled with the product code */
extern const char kAdhocGroupName[8] RR_DATA(0x1d3d34);

typedef struct CAdhocControl {
    int32_t state;                      /* AdhocState */
    int32_t handler;                    /* not -1: events are heard */
    int32_t events;                     /* a bit per event seen */
    int32_t error;
    int32_t found;                      /* consoles the last scan found */
    int32_t channel;
    bool started;
    bool joining;
} CAdhocControl;
RR_SIZE32(CAdhocControl, 0x1c);
extern CAdhocControl g_adhocControl;

void CAdhocControl_Init(CAdhocControl *self);
void CAdhocControl_Fini(CAdhocControl *self);
AdhocId *CAdhocControl_GetAdhocId(CAdhocControl *self);
int  CAdhocControl_GetState(CAdhocControl *self);
int  CAdhocControl_GetScanCount(CAdhocControl *self);
void CAdhocControl_SetState(CAdhocControl *self, int s);
void CAdhocControl_ClearEvents(CAdhocControl *self);
void CAdhocControl_OnEvent(CAdhocControl *self, int event, int error, void *arg);
void CAdhocControl_Clear(CAdhocControl *self);
int  CAdhocControl_BringUp(CAdhocControl *self);
int  CAdhocControl_StartScan(CAdhocControl *self);
int  CAdhocControl_JoinGroup(CAdhocControl *self);
int  CAdhocControl_LeaveGroup(CAdhocControl *self);
int  CAdhocControl_CountScan(CAdhocControl *self);
void CAdhocControl_Update(CAdhocControl *self);
void CAdhocControl_ShutDown(CAdhocControl *self);
void AdhocEventHandler(int event, int error, void *arg);
const char *AdhocEmptyName(void);

#endif
