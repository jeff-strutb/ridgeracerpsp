/* The wireless link: brings it up and down, looks for the game's group and joins it, and follows
   the progress in a state that the events of the network move on. */
#include <string.h>
#include "rr/rr_os.h"
#include "sound/NuSound.h"
#include "system/AdhocControl.h"
#include "system/NetSession.h"

enum { ERR_BUSY = (int)0x80000021, ERR_NO_LINK = (int)0x80410b03, ERR_LINK_LOST = (int)0x80410d0c };
enum { EVENT_ERROR = 1, EVENT_CONNECTED = 2, EVENT_DISCONNECTED = 4, EVENT_SCANNED = 8 };
enum { MAX_GROUPS = 64 };

AdhocId g_adhocId;
CAdhocControl g_adhocControl;

/* @from 0x0882d0
   An empty name. */
const char *AdhocEmptyName(void)
{
    return "";
}

/* @from 0x0882dc 0x0882fc 0x088aa4 0x088b18
   Starts down, with everything cleared. */
void CAdhocControl_Init(CAdhocControl *self)
{
    self->state = ADHOC_DOWN;
    CAdhocControl_Clear(self);
}

/* @from 0x08831c 0x088324 0x088b38
   Nothing to release. */
void CAdhocControl_Fini(CAdhocControl *self)
{
    (void)self;
}

/* @from 0x08832c
   The game's id on the network. */
AdhocId *CAdhocControl_GetAdhocId(CAdhocControl *self)
{
    (void)self;
    return &g_adhocId;
}

/* @from 0x088338 */
int CAdhocControl_GetState(CAdhocControl *self)
{
    return self->state;
}

/* @from 0x088340
   How many groups the last scan found on the channel. */
int CAdhocControl_GetScanCount(CAdhocControl *self)
{
    return self->found;
}

/* @from 0x088348 */
void CAdhocControl_SetState(CAdhocControl *self, int s)
{
    self->state = s;
}

/* @from 0x088350
   Forgets the events seen and the last error. */
void CAdhocControl_ClearEvents(CAdhocControl *self)
{
    self->events = 0;
    self->error = 0;
}

/* @from 0x08835c
   The network's event handler. */
void AdhocEventHandler(int event, int error, void *arg)
{
    CAdhocControl_OnEvent(&g_adhocControl, event, error, arg);
}

/* @from 0x088390
   Notes an event and moves the state on: an error leads to the failure states (and is told to the
   session), a connection completes a connect, a disconnection a disconnect; a finished scan is
   left for CountScan. */
void CAdhocControl_OnEvent(CAdhocControl *self, int event, int error, void *arg)
{
    (void)arg;
    switch (event) {
    case OS_NET_EV_ERROR:
        self->events |= EVENT_ERROR;
        self->error = error;
        if (error == ERR_NO_LINK || error == ERR_LINK_LOST) {
            self->state = ADHOC_FAILED;
            CNetSession_Fail(&g_netSession);
        } else {
            CNetSession_FailOnError(&g_netSession, error);
            self->state = ADHOC_ERROR;
        }
        break;
    case OS_NET_EV_CONNECTED:
        self->events |= EVENT_CONNECTED;
        self->error = 0;
        if (self->state == ADHOC_CONNECTING)
            self->state = ADHOC_CONNECTED;
        break;
    case OS_NET_EV_DISCONNECTED:
        self->events |= EVENT_DISCONNECTED;
        self->error = 0;
        self->joining = false;
        if (self->state == ADHOC_DISCONNECTING)
            self->state = ADHOC_DISCONNECTED;
        else if (self->state == ADHOC_FAILED_DISCONNECTING)
            self->state = ADHOC_FAILED_DISCONNECTED;
        break;
    case OS_NET_EV_SCANNED:
        self->events |= EVENT_SCANNED;
        self->error = 0;
        break;
    }
}

/* @from 0x0884cc
   No handler, no events, no channel, not started. */
void CAdhocControl_Clear(CAdhocControl *self)
{
    self->handler = -1;
    self->events = 0;
    self->error = 0;
    self->found = -1;
    self->started = false;
    self->joining = false;
    self->channel = -1;
}

/* @from 0x0884f0
   Brings the network up under the game's id and starts looking for groups. When it fails, everything
   is taken down again and the error returned. */
int CAdhocControl_BringUp(CAdhocControl *self)
{
    int r;

    if (self->started)
        os_net_term();
    CAdhocControl_Clear(self);
    memcpy(g_adhocId.product, GetProductCode(), sizeof g_adhocId.product);
    CAdhocControl_ClearEvents(self);
    r = os_net_init(g_adhocId.product, 0, AdhocEventHandler, NULL);
    if (r < 0) {
        CAdhocControl_ShutDown(self);
        return r;
    }
    self->started = true;
    self->state = ADHOC_INITIALISED;
    self->handler = 0;
    self->channel = os_net_channel();
    return CAdhocControl_StartScan(self);
}

/* @from 0x088664
   Starts looking for groups. */
int CAdhocControl_StartScan(CAdhocControl *self)
{
    int r;

    self->state = ADHOC_SCANNING;
    r = os_net_scan();
    if (r < 0)
        self->state = ADHOC_ERROR;
    return r;
}

/* @from 0x0886c0
   Joins the game's group, bringing the network up first when it is down. Returns 1 when that has
   begun, 0x80000021 while busy, or the network's error. */
int CAdhocControl_JoinGroup(CAdhocControl *self)
{
    int st, r;

    if (self->state == ADHOC_DOWN) {
        r = CAdhocControl_BringUp(self);
        if (r < 0)
            return r;
    }
    switch (self->state) {
    case ADHOC_SCANNING:
    case ADHOC_CONNECTING:
    case ADHOC_CONNECTED:
    case ADHOC_DISCONNECTING:
        return ERR_BUSY;
    }
    st = os_net_state();
    if (st != OS_NET_DISCONNECTED && st != OS_NET_SCANNING)
        return ERR_BUSY;
    self->state = ADHOC_CONNECTING;
    self->joining = true;
    r = os_net_connect(kAdhocGroupName);
    if (r >= 0)
        return 1;
    self->joining = false;
    return r;
}

/* @from 0x0887a8
   Leaves the group and waits until the network says so, or the player has closed the window. Returns
   1 after waiting, 0 when there was nothing to wait for, or the network's error. */
int CAdhocControl_LeaveGroup(CAdhocControl *self)
{
    int r;

    if (self->state == ADHOC_FAILED_DISCONNECTING) {
        while (self->state == ADHOC_FAILED_DISCONNECTING && os_net_state() != OS_NET_DISCONNECTED
               && !os_quit_requested())
            os_sleep_us(1000);
        return 1;
    }
    if (self->state == ADHOC_SCANNED) {
        self->state = ADHOC_DISCONNECTED;
        return 0;
    }
    if (!self->joining) {
        if (self->state == ADHOC_FAILED)
            self->state = ADHOC_FAILED_DISCONNECTED;
        else if (self->state == ADHOC_DISCONNECTING)
            self->state = ADHOC_DISCONNECTED;
        return 0;
    }
    self->state = self->state == ADHOC_FAILED ? ADHOC_FAILED_DISCONNECTING : ADHOC_DISCONNECTING;
    r = os_net_disconnect();
    self->joining = false;
    if (r < 0)
        return r;
    while ((self->state == ADHOC_DISCONNECTING || self->state == ADHOC_FAILED_DISCONNECTING)
           && !os_quit_requested())
        os_sleep_us(1000);
    return 1;
}

/* @from 0x0888c8
   After a finished scan, counts the groups on the channel. Returns 1 when counted, 0 while the scan
   runs or when the link was lost, or the network's error. */
int CAdhocControl_CountScan(CAdhocControl *self)
{
    OsNetGroup group[MAX_GROUPS];
    int i, n;

    if (!(self->events & EVENT_SCANNED))
        return 0;
    if (self->error == ERR_LINK_LOST) {
        self->found = -1;
        self->state = ADHOC_FAILED_DISCONNECTING;
        return 0;
    }
    n = os_net_groups(group, MAX_GROUPS);
    if (n < 0)
        return n;
    self->found = 0;
    for (i = 0; i < n && i < MAX_GROUPS; i++)
        if (group[i].channel == self->channel)
            self->found++;
    self->state = ADHOC_SCANNED;
    return 1;
}

/* @from 0x0889d0
   Once a tick: while scanning, looks for the scan's result. */
void CAdhocControl_Update(CAdhocControl *self)
{
    if (self->state == ADHOC_SCANNING)
        CAdhocControl_CountScan(self);
}

/* @from 0x088a10
   Takes the network down: leaves the group first. A failure's state is kept. */
void CAdhocControl_ShutDown(CAdhocControl *self)
{
    CAdhocControl_LeaveGroup(self);
    if (self->started) {
        self->handler = -1;
        os_net_term();
    }
    self->started = false;
    if (self->state != ADHOC_FAILED_DISCONNECTED && self->state != ADHOC_ERROR)
        self->state = ADHOC_DOWN;
}
