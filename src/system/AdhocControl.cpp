/* The ad hoc connection object file (retail 0x0882d0 to 0x088b58): the object that brings
   the console's wireless ad hoc networking up and down. It initialises the network
   libraries, scans for other consoles on the configured channel, joins the game's group and
   tracks the progress through a state number that the library's event handler advances.
   The single instance is g_adhocControl; the static data's start and exit entries end the file
   (0x088b18). The function at 0x0882d0 before it returns an empty name. */

#include <stdlib.h>
#include <string.h>

extern "C" {
int sceNetInit(int poolsize, int calloutprio, int calloutstack, int netintrprio, int netintrstack);
int sceNetTerm(void);
int sceNetAdhocInit(void);
int sceNetAdhocTerm(void);
int sceNetAdhocctlInit(int stacksize, int priority, void *adhocid);
int sceNetAdhocctlTerm(void);
int sceNetAdhocctlAddHandler(void (*handler)(int, int, void *), void *arg);
int sceNetAdhocctlDelHandler(int id);
int sceNetAdhocctlScan(void);
int sceNetAdhocctlConnect(const char *name);
int sceNetAdhocctlDisconnect(void);
int sceNetAdhocctlGetState(int *state);
int sceNetAdhocctlGetScanInfo(int *size, void *buf);
int sceUtilityGetSystemParamInt(int id, int *value);
int sceKernelDelayThread(unsigned int usec);
char *GetProductCode(void);
}

/* The game's ad hoc id: the type and the product code. */
struct AdhocId {
    int type;
    char product[9];
};
extern AdhocId g_adhocId;

/* The group name joined. */
extern char D_1d3d34[];

/* The network session object (g_netSession, another object file): told about connection errors. */
struct CNetSession {
    void Fail();
    void FailOnError(int error);
};
extern CNetSession g_netSession;

/* One entry of the scan result list. */
struct ScanInfo {
    ScanInfo *next;
    int channel;
};

/* The states:
   0 down, 1 initialised, 2 scanning, 3 scanned, 4 connecting, 5 connected, 6 disconnecting,
   7 disconnected, 8 connection failed, 9 disconnecting after a failure, 10 disconnected after
   a failure, 11 error. */
class CAdhocControl {
public:
    CAdhocControl();
    ~CAdhocControl();

    AdhocId *GetAdhocId();
    int GetState();
    int GetScanCount();
    void SetState(int s);
    void ClearEvents();
    void OnEvent(int event, int error, void *arg);
    void Clear();
    int BringUp();
    int StartScan();
    int JoinGroup();
    int LeaveGroup();
    int CountScan();
    void Update();
    void ShutDown();

    int state;
    int handler;
    int events;
    int error;
    int found;
    int channel;
    bool started;
    bool joining;
};

CAdhocControl g_adhocControl;

/* @implements 0x0882d0 us _Z14AdhocEmptyNamev
   WHAT IT DOES: Returns an empty name. */
const char *AdhocEmptyName()
{
    return "";
}

/* @implements 0x0882dc us _ZN13CAdhocControlC2Ev
   WHAT IT DOES: Starts in state 0 with everything cleared. */
/* @implements 0x0882fc us _ZN13CAdhocControlC1Ev
   WHAT IT DOES: The complete-object copy of the constructor above. */
CAdhocControl::CAdhocControl()
{
    state = 0;
    Clear();
}

/* @implements 0x08831c us _ZN13CAdhocControlD2Ev
   WHAT IT DOES: Nothing to release. */
/* @implements 0x088324 us _ZN13CAdhocControlD1Ev
   WHAT IT DOES: The complete-object copy of the destructor above. */
CAdhocControl::~CAdhocControl()
{
}

/* @implements 0x08832c us _ZN13CAdhocControl10GetAdhocIdEv
   WHAT IT DOES: Returns the game's ad hoc id. */
AdhocId *CAdhocControl::GetAdhocId()
{
    return &g_adhocId;
}

/* @implements 0x088338 us _ZN13CAdhocControl8GetStateEv
   WHAT IT DOES: Returns the state. */
int CAdhocControl::GetState()
{
    return state;
}

/* @implements 0x088340 us _ZN13CAdhocControl12GetScanCountEv
   WHAT IT DOES: Returns the number of consoles the last scan found on the channel. */
int CAdhocControl::GetScanCount()
{
    return found;
}

/* @implements 0x088348 us _ZN13CAdhocControl8SetStateEi
   WHAT IT DOES: Sets the state. */
void CAdhocControl::SetState(int s)
{
    state = s;
}

/* @implements 0x088350 us _ZN13CAdhocControl11ClearEventsEv
   WHAT IT DOES: Forgets the events seen and the last error. */
void CAdhocControl::ClearEvents()
{
    events = 0;
    error = 0;
}

/* @implements 0x08835c us _Z17AdhocEventHandleriiPv
   WHAT IT DOES: The library's event handler: passes the event to the object. */
void AdhocEventHandler(int event, int error, void *arg)
{
    g_adhocControl.OnEvent(event, error, arg);
}

/* @implements 0x088390 us _ZN13CAdhocControl7OnEventEiiPv
   WHAT IT DOES: Records a library event (as a flag bit) and advances the state: an error
   moves to the failure states (and tells the session), a connection completes a connect, a
   disconnection completes a disconnect, a finished scan is noted for CountScan. */
void CAdhocControl::OnEvent(int event, int err, void *arg)
{
    switch (event) {
    case 0:
        events |= 1;
        error = err;
        switch (err) {
        case (int)0x80410b03:
        case (int)0x80410d0c:
            SetState(8);
            g_netSession.Fail();
            break;
        default:
            g_netSession.FailOnError(err);
            SetState(11);
            break;
        }
        break;
    case 1:
        events |= 2;
        error = 0;
        if (GetState() == 4)
            SetState(5);
        break;
    case 2:
        events |= 4;
        error = 0;
        joining = 0;
        if (GetState() == 6)
            SetState(7);
        else if (GetState() == 9)
            SetState(10);
        break;
    case 3:
        events |= 8;
        error = 0;
        break;
    }
}

/* @implements 0x0884cc us _ZN13CAdhocControl5ClearEv
   WHAT IT DOES: Clears the object: no handler, no events, no channel, not started. */
void CAdhocControl::Clear()
{
    handler = -1;
    events = 0;
    error = 0;
    found = -1;
    started = 0;
    joining = 0;
    channel = -1;
}

/* @implements 0x0884f0 us _ZN13CAdhocControl7BringUpEv
   WHAT IT DOES: Brings ad hoc networking up: the network, ad hoc and ad hoc control libraries
   (with the game's product code), the event handler and the channel from the system
   settings (11 when automatic), then starts a scan. On a failure it shuts everything down
   again and returns the error. */
int CAdhocControl::BringUp()
{
    int r;
    Clear();
    r = sceNetInit(0x20000, 16, 0x2000, 16, 0x2000);
    if (r < 0)
        goto fail;
    r = sceNetAdhocInit();
    if (r < 0)
        goto fail;
    started = 1;
    memcpy(g_adhocId.product, GetProductCode(), 9);
    r = sceNetAdhocctlInit(0x4000, 18, &g_adhocId);
    if (r < 0)
        goto fail;
    SetState(1);
    ClearEvents();
    r = sceNetAdhocctlAddHandler(AdhocEventHandler, 0);
    if (r < 0)
        goto fail;
    handler = r;
    channel = 0;
    r = sceUtilityGetSystemParamInt(2, &channel);
    if (r < 0)
        goto fail;
    if (channel == 0)
        channel = 11;
    return StartScan();
fail:
    ShutDown();
    return r;
}

/* @implements 0x088664 us _ZN13CAdhocControl9StartScanEv
   WHAT IT DOES: Starts a scan for other consoles (state 2; 11 when it cannot start). */
int CAdhocControl::StartScan()
{
    SetState(2);
    int r = sceNetAdhocctlScan();
    if (r < 0)
        SetState(11);
    return r;
}

/* @draft 0x0886c0 us _ZN13CAdhocControl9JoinGroupEv
   WHAT IT DOES: Joins the game's group, bringing networking up first when it is down.
   Returns 1 when the connect started, 0x80000021 while busy, or a library error.
   Remaining difference: on a failed connect retail clears the joining flag before copying
   the error into the result register (two words). sched1 decides it: the block's jump to the
   return label has a true dependence on the result copy (priority 2) and only an anti one on
   the store (priority 1). Ending the function with the fail path (separate busy returns)
   removes that jump but bbro then lays the function out 16 bytes longer. */
int CAdhocControl::JoinGroup()
{
    int s, st, r, c;
    if (GetState() == 0) {
        int e = BringUp();
        if (e < 0)
            return e;
    }
    s = GetState();
    if (s == 2)
        goto busy;
    if (s == 4)
        goto busy;
    if (s == 5)
        goto busy;
    if (s == 6)
        goto busy;
    r = sceNetAdhocctlGetState(&st);
    if (r < 0)
        return r;
    if (st != 0 && st != 2)
        return 0x80000021;
    SetState(4);
    joining = 1;
    c = sceNetAdhocctlConnect(D_1d3d34);
    if (c >= 0)
        return 1;
    joining = 0;
    return c;
busy:
    return 0x80000021;
}

/* @draft 0x0887a8 us _ZN13CAdhocControl10LeaveGroupEv
   WHAT IT DOES: Leaves the group and waits until the library reports the disconnection.
   Returns 1 after waiting, 0 when there was nothing to wait for, or a library error.
   Remaining difference: retail keeps the result in a0 (this source gets a1), and loads the
   constant 9 for the wait loop before the joining flag store. The +4 B: retail has one
   delay call in the final loop (the s == 6 branch jumps into the s == 9 arm's call, li a0,1000
   in its slot); here both arms keep a call. `s == 6 || s == 9` (nmQ) loses the saved 6/9
   registers, 68 words, reverted. */
int CAdhocControl::LeaveGroup()
{
    if (GetState() == 9) {
        while (GetState() == 9)
            sceKernelDelayThread(1000);
        return 1;
    }
    int s = GetState();
    if (s == 3) {
        SetState(7);
        return 0;
    }
    if (!joining) {
        if (s == 8)
            SetState(10);
        else if (s == 6)
            SetState(7);
        return 0;
    }
    if (s == 8)
        SetState(9);
    else
        SetState(6);
    int r = sceNetAdhocctlDisconnect();
    if (r < 0) {
        joining = 0;
        return r;
    }
    joining = 0;
    for (;;) {
        switch (GetState()) {
        case 6:
        case 9:
            sceKernelDelayThread(1000);
            continue;
        }
        return 1;
    }
}

/* @implements 0x0888c8 us _ZN13CAdhocControl9CountScanEv
   WHAT IT DOES: After a finished scan, counts the consoles found on the configured channel
   (state 3). Returns 1 when counted, 0 while the scan runs or when it failed with a
   connection error (state 9), or a library error. */
int CAdhocControl::CountScan()
{
    if (!(events & 8))
        return 0;
    if (error == (int)0x80410d0c) {
        found = -1;
        SetState(9);
        return 0;
    }
    int size = 0;
    int r = sceNetAdhocctlGetScanInfo(&size, 0);
    if (r < 0)
        return r;
    found = 0;
    if (size != 0) {
        ScanInfo *buf = (ScanInfo *)malloc(size);
        r = sceNetAdhocctlGetScanInfo(&size, buf);
        if (r < 0) {
            free(buf);
            return r;
        }
        for (ScanInfo *p = buf; p != 0; p = p->next)
            if (p->channel == channel)
                found++;
        free(buf);
    }
    SetState(3);
    return 1;
}

/* @implements 0x0889d0 us _ZN13CAdhocControl6UpdateEv
   WHAT IT DOES: Per frame: while scanning, checks for the scan result. */
void CAdhocControl::Update()
{
    if (GetState() == 2)
        CountScan();
}

/* @implements 0x088a10 us _ZN13CAdhocControl8ShutDownEv
   WHAT IT DOES: Takes ad hoc networking down: leaves the group, removes the handler and shuts
   the libraries down; then returns to state 0 unless a failure state (10, 11) is kept. */
void CAdhocControl::ShutDown()
{
    LeaveGroup();
    if (started) {
        if (handler >= 0) {
            sceNetAdhocctlDelHandler(handler);
            handler = -1;
        }
        sceNetAdhocctlTerm();
        sceNetAdhocTerm();
        sceNetTerm();
    }
    started = 0;
    int s = GetState();
    if (s != 10 && s != 11)
        SetState(0);
}

/* @implements 0x088aa4 us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, constructs the ad hoc object; at exit, destroys it. */

/* @implements 0x088b18 us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x088b38 us _GLOBAL__D_
   WHAT IT DOES: The exit entry for this file's static data. */
