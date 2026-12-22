/* The network session object file (retail 0x085344 to 0x088290): the wireless game session
   built on the ad hoc matching library. One console hosts (mode 0) and the others join it
   (mode 1). The host keeps the member table (eight 40-byte entries, entry 0 being itself),
   numbers the members, and sends the table, its own state and the session record to
   everyone over a PDP socket on port 12345; the clients ask to join, follow the host's
   table, and time members out when the matching library no longer lists them. The single
   instance is g_netSession; its static data's start and exit entries follow the file
   (0x088290, 0x0882b0). */

#include <string.h>

extern "C" {
int sceKernelWaitSema(int id, int signal, unsigned int *timeout);
int sceKernelSignalSema(int id, int signal);
int sceKernelCreateSema(const char *name, unsigned int attr, int init, int max, void *opt);
int sceKernelDeleteSema(int id);
unsigned int sceKernelGetSystemTimeLow(void);
int sceNetGetLocalEtherAddr(char *mac);
int sceNetAdhocPdpCreate(char *mac, unsigned short port, unsigned int bufsize, int flag);
int sceNetAdhocPdpSend(int id, const char *to, unsigned short port, const void *data,
                       unsigned int len, unsigned int timeout, int flag);
int sceNetAdhocPdpRecv(int id, char *from, unsigned short *port, void *data, int *len,
                       unsigned int timeout, int flag);
int sceNetAdhocPdpDelete(int id, int flag);
int sceNetAdhocMatchingInit(int poolsize);
int sceNetAdhocMatchingTerm(void);
int sceNetAdhocMatchingCreate(int mode, int maxpeers, unsigned short port, int bufsize,
                              unsigned int hello, unsigned int ping, int resend,
                              unsigned int msgdelay, void (*handler)(int, int, unsigned char *, int, void *));
int sceNetAdhocMatchingStart(int id, int prio, int stack, int hprio, int hstack, int optlen,
                             void *opt);
int sceNetAdhocMatchingStop(int id);
int sceNetAdhocMatchingDelete(int id);
int sceNetAdhocMatchingSelectTarget(int id, const char *mac, int optlen, void *opt);
int sceNetAdhocMatchingCancelTarget(int id, const char *mac);
int sceNetAdhocMatchingSetHelloOpt(int id, int optlen, void *opt);
int sceNetAdhocMatchingGetMembers(int id, int *len, void *buf);
int sceNetAdhocMatchingGetPoolMaxAlloc(void);
int iprintf(const char *fmt, ...);
}

/* The ad hoc connection object (g_adhocControl, AdhocControl.cpp). */
class CAdhocControl {
public:
    int GetState();
    int GetScanCount();
    int BringUp();
    int JoinGroup();
    void Update();
    void ShutDown();
};
extern CAdhocControl g_adhocControl;

/* The game packet processor (g_gamePacketProc, GamePacketProc.cpp): takes a game packet. */
struct GamePacketProc;
extern GamePacketProc g_gamePacketProc;
extern "C" void ReceiveGamePacket(GamePacketProc *p, char *from, int type, void *data, int size) __asm__("_ZN14GamePacketProc7ReceiveEiiPci");

/* The broadcast address. */
extern char g_broadcastMac[];

/* One member of the matching library's member list. */
struct Member {
    Member *next;
    char mac[6];
    char pad[2];
};

/* The session record a console announces (28 bytes): the session status, the host flag, the
   team, the host's MAC address, the race settings, the member count and the start time. */
struct Rec {
    int m0;
    int m4;
    char m8;
    char sessionStatus;
    char hostFlag;
    char team;
    char mac[6];
    char raceSettings;
    unsigned char memberCount;
    int m20;
    int startTime;
};

/* A member table entry (40 bytes): the member's status, number, MAC address, car, colours,
   record, finishing time, gap and distance (the layout of NetEntry in WirelessBattleModeJob). */
struct Entry {
    int m0;
    int m4;
    char m8;
    char m9;
    char status;
    char number;
    char mac[6];
    char present;
    unsigned char car;
    int colours;
    int record;
    int time;
    int gap;
    int distance;
};

/* The 8-byte member state packet. */
struct StatePacket {
    int colours;
    char status;
    char car;
};

class CNetSession {
public:
    CNetSession();
    ~CNetSession();

    void Clear();
    void ResetTimers() { for (int i = 0; i < 8; i++) timer[i] = 30000000; }
    void SetState(int s);
    void SetMemberStatus(char v);
    void SetSessionStatus(char v);
    char GetMemberStatus();
    char GetSessionStatus();
    void Fail();
    void FailOnError(int error);
    void HandleMatchingEvent(int id, int event, unsigned char *mac, int optlen, void *opt);
    void HostHandleMatchingEvent(int id, int event, unsigned char *mac, int optlen, void *opt);
    void ClientHandleMatchingEvent(int id, int event, unsigned char *mac, int optlen, void *opt);
    void ClearOtherMembers();
    Entry *FindFreeMember();
    Rec *FindHostSeenByMac(const char *mac);
    int CountMembers();
    void NumberMembers();
    Entry *FindMemberByNumber(int n);
    int FindOtherMemberIndex(int n);
    Entry *FindMemberByMac(const char *mac, unsigned char self);
    void ForgetHostsSeen();
    Rec *FindHostSeenSlot(Rec *r);
    int ForgetHostSeen(Rec *r);
    int ForgetHostSeenByMac(const char *mac);
    void ClearJoinRequests();
    Entry *FindJoinRequestSlot(Entry *r);
    int RemoveJoinRequest(Entry *r);
    int TakeSemaphore(char tag);
    int ReleaseSemaphore(char tag);
    int RequestJoin(Rec *r);
    int WithdrawJoinRequest(Rec *r);
    int AcceptJoinRequest(Entry *r);
    int RefuseJoinRequest(Entry *r);
    int IsUp();
    int GetMatchingMembers(Member *buf);
    bool IsOpenToJoin();
    void OpenLobby();
    void StartRaceAsHost();
    bool IsRaceStarting();
    void AcknowledgeRaceStart();
    bool HasJoinedHost();
    int SetReady(bool b);
    int AllMembersHaveStatus(int v, unsigned char self);
    int AreOthersReady();
    int OpenSocket();
    int SendRaw(const char *to, void *data, int len);
    int SendPacket(const char *to, int type, void *data, int len);
    int SendPacketWithHeader(const char *to, int type, unsigned int header, void *data, int len);
    int ReceiveRaw(char *from, unsigned short *port, void *buf, int *len);
    int CloseSocket();
    int BroadcastMemberTable();
    int SendGamePacket(const char *to, int header, void *data, int len);
    int BroadcastMemberEntry();
    int BroadcastMemberState();
    int AnnounceMemberEntry();
    int AnnounceMemberState();
    int BroadcastSessionRecord();
    int BroadcastSessionStatus();
    int UpdateHelloData();
    int AnnounceSessionRecord();
    int AnnounceSessionStatus();
    void ReceiveMemberTable(char *from, char *data, unsigned int len);
    void ReceiveMemberEntry(char *from, char *data, int len);
    void ReceiveMemberState(char *from, char *data, int len);
    void ReceiveSessionRecord(char *from, char *data, int len);
    void ReceiveSessionStatus(char *from, char *data, int len);
    int ReceiveAndDispatch();
    int GetPoolMaxAlloc();
    int Start(int mode, Rec *r, Entry *e);
    int StartMatching();
    int StopMatching();
    void MeasureFrameTime();
    void StepRecordThrottle();
    void StepMemberThrottle();
    int EndIfClosed();
    int WatchHost(bool quick);
    int HandleJoinRequests();
    int WatchMembers();
    int StopTakingMembers(bool v);
    int ResumeTakingMembers();
    int JoinedClientFrame();
    int Leave();
    int WaitForAdhoc();
    int ClientFrame();
    int HostFrame();
    int WaitForJoinAnswer();
    int NetSessionFrame();
    void End();
    void EndWithFailure();

    int state;              /* 0 */
    int mode;               /* 4: 0 host, 1 client */
    bool matchingInited;
    bool running;           /* 9 */
    bool accepting;
    bool closedByHost;
    int sema;               /* 12 */
    int matching;           /* 16 */
    int pdp;                /* 20 */
    int last;               /* 24 */
    int dt;                 /* 28 */
    int hostTimer;
    int broadcastTimer;
    int recordThrottle;
    int memberThrottle;
    int timer[8];           /* 48 */
    bool recordPending;
    bool memberPending;
    Rec self;               /* 84 */
    Rec pend[2];            /* 112 */
    Entry ent[8];           /* 168 */
    Entry req[4];           /* 488 */
    char rbuf[512];         /* 648 */
    char sbuf[512];         /* 1160 */
};

/* @implements 0x085344 us _Z16MemberListHasMacP6MemberPKc
   WHAT IT DOES: Tells whether a MAC address is in a member list. */
int MemberListHasMac(Member *m, const char *mac)
{
    while (m) {
        if (memcmp(m->mac, mac, 6) == 0)
            return 1;
        m = m->next;
    }
    return 0;
}

CNetSession g_netSession;

/* @implements 0x0853a0 us _ZN11CNetSessionC2Ev
   WHAT IT DOES: Constructs the session: clears it. */
/* @implements 0x0853bc us _ZN11CNetSessionC1Ev
   WHAT IT DOES: The complete-object copy of the constructor above. */
/* @implements 0x0853d8 us _ZN11CNetSessionD2Ev
   WHAT IT DOES: Nothing to release. */
/* @implements 0x0853e0 us _ZN11CNetSessionD1Ev
   WHAT IT DOES: The complete-object copy of the destructor above. */
CNetSession::CNetSession()
{
    Clear();
}

CNetSession::~CNetSession()
{
}

/* @implements 0x0853e8 us _ZN11CNetSession5ClearEv
   WHAT IT DOES: Clears the session: state 0, host mode, no semaphore or socket, every timer
   at 30 s, an empty member table and empty packet buffers. */
void CNetSession::Clear()
{
    int i;
    state = 0;
    mode = 0;
    matchingInited = 1;
    running = 0;
    closedByHost = 0;
    sema = -1;
    matching = 0;
    last = 0;
    dt = 0;
    hostTimer = 0;
    broadcastTimer = 0;
    memberThrottle = 0;
    recordThrottle = 0;
    accepting = 1;
    pdp = -1;
    ResetTimers();
    memberPending = 0;
    recordPending = 0;
    memset(&self, 0, sizeof self);
    ForgetHostsSeen();
    memset(ent, 0, sizeof ent);
    for (i = 0; i < 8; i++)
        ent[i].number = -1;
    ClearJoinRequests();
    memset(sbuf, 0, sizeof sbuf);
    memset(rbuf, 0, sizeof rbuf);
}

/* @implements 0x0854ec us _ZN11CNetSession8SetStateEi
   WHAT IT DOES: Sets the state. */
void CNetSession::SetState(int s)
{
    state = s;
}

/* @implements 0x0854f4 us _ZN11CNetSession15SetMemberStatusEc
   WHAT IT DOES: Sets this console's member status. */
void CNetSession::SetMemberStatus(char v)
{
    ent[0].status = v;
}

/* @implements 0x0854fc us _ZN11CNetSession16SetSessionStatusEc
   WHAT IT DOES: Sets the session status announced. */
void CNetSession::SetSessionStatus(char v)
{
    self.sessionStatus = v;
}

/* @implements 0x085504 us _ZN11CNetSession15GetMemberStatusEv
   WHAT IT DOES: Returns this console's member status. */
char CNetSession::GetMemberStatus()
{
    return ent[0].status;
}

/* @implements 0x08550c us _ZN11CNetSession16GetSessionStatusEv
   WHAT IT DOES: Returns the session status. */
char CNetSession::GetSessionStatus()
{
    return self.sessionStatus;
}

/* @implements 0x085514 us _ZN11CNetSession4FailEv
   WHAT IT DOES: Moves to the failure state 10. */
void CNetSession::Fail()
{
    SetState(10);
}

/* @implements 0x085530 us _ZN11CNetSession11FailOnErrorEi
   WHAT IT DOES: Moves to the failure state 10 on a connection error. */
void CNetSession::FailOnError(int error)
{
    SetState(10);
}

/* @implements 0x08554c us _Z20MatchingEventHandleriiPhiPv
   WHAT IT DOES: The matching library's event handler: passes the event to the session. */
void MatchingEventHandler(int id, int event, unsigned char *mac, int optlen, void *opt)
{
    g_netSession.HandleMatchingEvent(id, event, mac, optlen, opt);
}

/* @implements 0x085590 us _ZN11CNetSession19HandleMatchingEventEiiPhiPv
   WHAT IT DOES: Handles a matching event under the session's semaphore, as the host or as a
   client. */
void CNetSession::HandleMatchingEvent(int id, int event, unsigned char *mac, int optlen, void *opt)
{
    TakeSemaphore('E');
    if (mode == 0)
        HostHandleMatchingEvent(id, event, mac, optlen, opt);
    else
        ClientHandleMatchingEvent(id, event, mac, optlen, opt);
    ReleaseSemaphore('E');
}

/* @implements 0x085638 us _ZN11CNetSession23HostHandleMatchingEventEiiPhiPv
   WHAT IT DOES: The host's matching events: a join request is queued; a member that leaves,
   times out or says goodbye is dropped from the table and the members renumbered. */
void CNetSession::HostHandleMatchingEvent(int id, int event, unsigned char *mac, int optlen, void *opt)
{
    Entry *e;
    switch (event) {
    case 2:
        e = FindJoinRequestSlot((Entry *)opt);
        if (e)
            *e = *(Entry *)opt;
        break;
    case 3:
    case 8:
    case 10:
        e = FindMemberByMac((char *)mac, 0);
        if (e) {
            e->present = 0;
            NumberMembers();
            broadcastTimer = 0;
        }
        break;
    case 0:
    case 1:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
        break;
    }
}

/* @implements 0x08570c us _ZN11CNetSession25ClientHandleMatchingEventEiiPhiPv
   WHAT IT DOES: A client's matching events: hellos list or forget the hosts seen, the host
   leaving ends the session, a refusal or an acceptance answers the join, and a host lost
   clears the joined flag. */
void CNetSession::ClientHandleMatchingEvent(int id, int event, unsigned char *mac, int optlen, void *opt)
{
    Rec *r;
    switch (event) {
    case 1:
        if (optlen == 0) {
            ForgetHostSeenByMac((char *)mac);
        } else if (optlen == 28) {
            r = FindHostSeenSlot((Rec *)opt);
            if (r)
                *r = *(Rec *)opt;
        }
        break;
    case 3:
        if (memcmp(self.mac, mac, 6) == 0)
            SetState(9);
        break;
    case 4:
        self.hostFlag = 0;
        SetState(4);
        break;
    case 6:
        hostTimer = 30000000;
        self = *(Rec *)opt;
        self.hostFlag = 1;
        SetState(5);
        break;
    case 8:
    case 10:
        if (memcmp(self.mac, mac, 6) == 0) {
            Entry *e;
            self.hostFlag = 0;
            e = FindMemberByMac((char *)mac, 0);
            if (e)
                e->present = 0;
        }
        break;
    }
}

/* @implements 0x0858a8 us _ZN11CNetSession17ClearOtherMembersEv
   WHAT IT DOES: Empties the member table except entry 0. */
void CNetSession::ClearOtherMembers()
{
    int i;
    for (i = 1; i < 8; i++) {
        memset(&ent[i], 0, sizeof ent[i]);
        ent[i].number = -1;
    }
}

/* @implements 0x0858f4 us _ZN11CNetSession14FindFreeMemberEv
   WHAT IT DOES: Returns a free member table entry (not entry 0), or 0. */
Entry *CNetSession::FindFreeMember()
{
    int i;
    for (i = 1; i < 8; i++)
        if (!ent[i].present)
            return &ent[i];
    return 0;
}

/* @implements 0x085928 us _ZN11CNetSession17FindHostSeenByMacEPKc
   WHAT IT DOES: Finds a host seen with the given MAC address. */
Rec *CNetSession::FindHostSeenByMac(const char *mac)
{
    int i;
    for (i = 0; i < 2; i++)
        if (pend[i].hostFlag && memcmp(pend[i].mac, mac, 6) == 0)
            return &pend[i];
    return 0;
}

/* @implements 0x0859b4 us _ZN11CNetSession12CountMembersEv
   WHAT IT DOES: Counts the members in the table. */
int CNetSession::CountMembers()
{
    int i, n = 0;
    for (i = 0; i < 8; i++)
        n += ent[i].present != 0;
    return n;
}

/* @implements 0x0859e0 us _ZN11CNetSession13NumberMembersEv
   WHAT IT DOES: Numbers the members: this console 0, the others from 1 in table order; keeps
   the member count in the session record. */
void CNetSession::NumberMembers()
{
    int i, n = 1;
    ent[0].number = 0;
    for (i = 1; i < 8; i++) {
        if (ent[i].present)
            ent[i].number = n++;
        else
            ent[i].number = -1;
    }
    self.memberCount = n;
}

/* @implements 0x085a1c us _ZN11CNetSession18FindMemberByNumberEi
   WHAT IT DOES: Returns the member with the given number, or 0. */
Entry *CNetSession::FindMemberByNumber(int n)
{
    int i;
    for (i = 0; i < 8; i++) {
        if (!ent[i].present)
            continue;
        if (n == ent[i].number)
            return &ent[i];
    }
    return 0;
}

/* @implements 0x085a58 us _ZN11CNetSession20FindOtherMemberIndexEi
   WHAT IT DOES: Returns the table index of the other member with the given number, or -1. */
int CNetSession::FindOtherMemberIndex(int n)
{
    int i;
    for (i = 1; i < 8; i++) {
        if (!ent[i].present)
            continue;
        if (n == ent[i].number)
            return i;
    }
    return -1;
}

/* @implements 0x085a9c us _ZN11CNetSession15FindMemberByMacEPKch
   WHAT IT DOES: Finds a member by MAC address, entry 0 included only when asked. */
Entry *CNetSession::FindMemberByMac(const char *mac, unsigned char self)
{
    int i;
    for (i = !self; i < 8; i++) {
        if (!ent[i].present)
            continue;
        if (memcmp(mac, ent[i].mac, 6) == 0)
            return &ent[i];
    }
    return 0;
}

/* @implements 0x085b28 us _ZN11CNetSession15ForgetHostsSeenEv
   WHAT IT DOES: Forgets the hosts seen. */
void CNetSession::ForgetHostsSeen()
{
    memset(pend, 0, sizeof pend);
}

/* @implements 0x085b64 us _ZN11CNetSession16FindHostSeenSlotEP3Rec
   WHAT IT DOES: Returns the slot of a host seen with the record's address, else a free slot,
   else 0. */
Rec *CNetSession::FindHostSeenSlot(Rec *r)
{
    int i;
    for (i = 0; i < 2; i++)
        if (pend[i].hostFlag == 1 && memcmp(pend[i].mac, r->mac, 6) == 0)
            return &pend[i];
    for (int j = 0; j < 2; j++)
        if (!pend[j].hostFlag)
            return &pend[j];
    return 0;
}

/* @implements 0x085c30 us _ZN11CNetSession14ForgetHostSeenEP3Rec
   WHAT IT DOES: Forgets the host seen with the record's address; tells whether there was one. */
int CNetSession::ForgetHostSeen(Rec *r)
{
    int i, found = 0;
    for (i = 0; i < 2; i++) {
        if (pend[i].hostFlag == 1 && memcmp(pend[i].mac, r->mac, 6) == 0) {
            pend[i].hostFlag = 0;
            found = 1;
        }
    }
    return found;
}

/* @implements 0x085cc0 us _ZN11CNetSession19ForgetHostSeenByMacEPKc
   WHAT IT DOES: Forgets the host seen with the given address; tells whether there was one. */
int CNetSession::ForgetHostSeenByMac(const char *mac)
{
    int i, found = 0;
    for (i = 0; i < 2; i++) {
        if (pend[i].hostFlag == 1 && memcmp(pend[i].mac, mac, 6) == 0) {
            pend[i].hostFlag = 0;
            found = 1;
        }
    }
    return found;
}

/* @implements 0x085d50 us _ZN11CNetSession17ClearJoinRequestsEv
   WHAT IT DOES: Empties the join request queue. */
void CNetSession::ClearJoinRequests()
{
    memset(req, 0, sizeof req);
}

/* @implements 0x085d74 us _ZN11CNetSession19FindJoinRequestSlotEP5Entry
   WHAT IT DOES: Returns the queued request from the entry's address, else a free slot, else 0. */
Entry *CNetSession::FindJoinRequestSlot(Entry *r)
{
    int i;
    for (i = 0; i < 4; i++)
        if (req[i].present == 1 && memcmp(req[i].mac, r->mac, 6) == 0)
            return &req[i];
    for (int j = 0; j < 4; j++)
        if (!req[j].present)
            return &req[j];
    return 0;
}

/* @implements 0x085e30 us _ZN11CNetSession17RemoveJoinRequestEP5Entry
   WHAT IT DOES: Removes the queued request from the entry's address; tells whether there was
   one. */
int CNetSession::RemoveJoinRequest(Entry *r)
{
    int i;
    if (!r)
        return 0;
    for (i = 0; i < 4; i++) {
        if (req[i].present == 1 && memcmp(req[i].mac, r->mac, 6) == 0) {
            req[i].present = 0;
            return 1;
        }
    }
    return 0;
}

/* @implements 0x085ed0 us _ZN11CNetSession13TakeSemaphoreEc
   WHAT IT DOES: Takes the session semaphore (0.1 s timeout); reports a timeout with the
   caller's tag. */
int CNetSession::TakeSemaphore(char tag)
{
    unsigned int timeout;
    int r;
    if (sema < 0)
        return 0;
    timeout = 100000;
    r = sceKernelWaitSema(sema, 1, &timeout);
    if (timeout == 0)
        iprintf("sema %c timeout! %d, rv=%08x\n", tag, 0, r);
    return r;
}

/* @implements 0x085f58 us _ZN11CNetSession16ReleaseSemaphoreEc
   WHAT IT DOES: Releases the session semaphore. */
int CNetSession::ReleaseSemaphore(char tag)
{
    if (sema < 0)
        return 0;
    return sceKernelSignalSema(sema, 1);
}

/* @draft 0x085f90 us _ZN11CNetSession11RequestJoinEP3Rec
   WHAT IT DOES: Asks a host seen to let this console join (a record without the host flag
   means go back to the host list).
   HOW: each bad state returns on its own, as in WithdrawJoinRequest; then the wait for the
   answer starts (30 s) and the host is selected with this console's member entry.
   WAITS: no
   entry: r the host's record; exit: 1 asked, 0 not in a state to ask, or the library's error
   Remaining difference: 60 words, 288 bytes against 284: this and r have each other's saved
   register (priorities 1234 and 1214), and the address of g_adhocControl is formed before the
   state >= 7 branch; retail forms it after. */
int CNetSession::RequestJoin(Rec *r)
{
    int ret;
    if (!r->hostFlag) {
        SetState(4);
        return 1;
    }
    if (state < 2)
        return 0;
    if (state >= 7)
        return 0;
    if (g_adhocControl.GetState() != 5)
        return 0;
    SetState(3);
    hostTimer = 30000000;
    ret = sceNetAdhocMatchingSelectTarget(matching, r->mac, 40, &ent[0]);
    if (ret < 0) {
        ForgetHostSeen(r);
        return ret;
    }
    ForgetHostSeen(r);
    self = *r;
    return 1;
}

/* @implements 0x0860ac us _ZN11CNetSession19WithdrawJoinRequestEP3Rec
   WHAT IT DOES: Withdraws a join request to a host. */
int CNetSession::WithdrawJoinRequest(Rec *r)
{
    int ret;
    if (!r->hostFlag)
        return 1;
    if (state < 2)
        return 0;
    if (state >= 7)
        return 0;
    if (g_adhocControl.GetState() != 5)
        return 0;
    ret = sceNetAdhocMatchingCancelTarget(matching, r->mac);
    if (ret < 0) {
        ForgetHostSeen(r);
        return ret;
    }
    ForgetHostSeen(r);
    self.hostFlag = 0;
    SetState(2);
    return 1;
}

/* @implements 0x086170 us _ZN11CNetSession17AcceptJoinRequestEP5Entry
   WHAT IT DOES: The host accepts a queued join request: the member goes into the table. */
int CNetSession::AcceptJoinRequest(Entry *r)
{
    int ret;
    Entry *e;
    if (!r->present)
        return 1;
    if (state != 8)
        return 0;
    if (g_adhocControl.GetState() != 5)
        return 0;
    ret = sceNetAdhocMatchingSelectTarget(matching, r->mac, 28, &self);
    if (ret < 0) {
        RemoveJoinRequest(r);
        return ret;
    }
    e = FindFreeMember();
    if (e)
        *e = *r;
    RemoveJoinRequest(r);
    return 1;
}

/* @implements 0x086274 us _ZN11CNetSession17RefuseJoinRequestEP5Entry
   WHAT IT DOES: The host refuses a queued join request. */
int CNetSession::RefuseJoinRequest(Entry *r)
{
    int ret;
    if (!r->present)
        return 1;
    if (state != 8)
        return 0;
    if (g_adhocControl.GetState() != 5)
        return 0;
    ret = sceNetAdhocMatchingCancelTarget(matching, r->mac);
    if (ret < 0) {
        RemoveJoinRequest(r);
        return ret;
    }
    RemoveJoinRequest(r);
    return 1;
}

/* @implements 0x086324 us _ZN11CNetSession4IsUpEv
   WHAT IT DOES: Tells whether the session is up (state 6 or 8). */
int CNetSession::IsUp()
{
    int r = 0;
    if (state == 6)
        r = 1;
    else if (state == 8)
        r = 1;
    return r;
}

/* @implements 0x086350 us _ZN11CNetSession18GetMatchingMembersEP6Member
   WHAT IT DOES: Reads the matching library's member list (at most 16 members) into a buffer;
   an empty list when the session is not up. */
int CNetSession::GetMatchingMembers(Member *buf)
{
    if (state == 5)
        goto get;
    if (state == 6)
        goto get;
    if (state == 8)
        goto get;
    buf->next = 0;
    return 0;
get:
    if (g_adhocControl.GetState() != 5) {
        buf->next = 0;
        return 0;
    }
    {
        int len = 0;
        int r = sceNetAdhocMatchingGetMembers(matching, &len, 0);
        if (r < 0)
            return r;
        if ((unsigned int)len > 192)
            return 0;
        r = sceNetAdhocMatchingGetMembers(matching, &len, buf);
        if (r < 0)
            return r;
        return 1;
    }
}

/* @implements 0x08640c us _ZN11CNetSession12IsOpenToJoinEv
   WHAT IT DOES: The host's flag 10 as host, else whether the session status is 0. */
bool CNetSession::IsOpenToJoin()
{
    if (mode == 0)
        return accepting;
    return GetSessionStatus() == 0;
}

/* @implements 0x086440 us _ZN11CNetSession9OpenLobbyEv
   WHAT IT DOES: Sets the session status 5 and announces it. */
void CNetSession::OpenLobby()
{
    SetSessionStatus(5);
    AnnounceSessionStatus();
}

/* @implements 0x086470 us _ZN11CNetSession15StartRaceAsHostEv
   WHAT IT DOES: As host, sets the session status and this console's member status to 4 and
   announces both. */
void CNetSession::StartRaceAsHost()
{
    if (mode != 0)
        return;
    SetSessionStatus(4);
    AnnounceSessionStatus();
    SetMemberStatus(4);
    AnnounceMemberState();
}

/* @implements 0x0864c8 us _ZN11CNetSession14IsRaceStartingEv
   WHAT IT DOES: Tells whether the session status is 4. */
bool CNetSession::IsRaceStarting()
{
    return GetSessionStatus() == 4;
}

/* @implements 0x0864ec us _ZN11CNetSession20AcknowledgeRaceStartEv
   WHAT IT DOES: Sets this console's member status to 4 and announces it. */
void CNetSession::AcknowledgeRaceStart()
{
    SetMemberStatus(4);
    AnnounceMemberState();
}

/* @implements 0x08651c us _ZN11CNetSession13HasJoinedHostEv
   WHAT IT DOES: Tells whether this console has joined a host. */
bool CNetSession::HasJoinedHost()
{
    return self.hostFlag != 0;
}

/* @implements 0x086528 us _ZN11CNetSession8SetReadyEb
   WHAT IT DOES: Sets this console's member status to 3 (ready) or 0 and announces the table;
   nothing to do when it is already so. */
int CNetSession::SetReady(bool b)
{
    if (b) {
        if (GetMemberStatus() != 3) {
            SetMemberStatus(3);
            return AnnounceMemberEntry();
        }
    } else {
        if (GetMemberStatus()) {
            SetMemberStatus(0);
            return AnnounceMemberEntry();
        }
    }
    return 1;
}

/* @implements 0x086598 us _ZN11CNetSession20AllMembersHaveStatusEih
   WHAT IT DOES: Tells whether every member (this console included only when asked) has the
   given member status. */
int CNetSession::AllMembersHaveStatus(int v, unsigned char self)
{
    int i;
    for (i = !self; i < 8; i++) {
        if (!ent[i].present)
            continue;
        if (ent[i].status != v)
            return 0;
    }
    return 1;
}

/* @implements 0x0865e8 us _ZN11CNetSession14AreOthersReadyEv
   WHAT IT DOES: Tells whether all the other members are ready. */
int CNetSession::AreOthersReady()
{
    return AllMembersHaveStatus(3, 0);
}

/* @implements 0x086608 us _ZN11CNetSession10OpenSocketEv
   WHAT IT DOES: Opens the PDP socket on port 12345 (closing an open one first). */
int CNetSession::OpenSocket()
{
    char mac[8];
    int r;
    if (g_adhocControl.GetState() != 5)
        return -1;
    if (pdp >= 0) {
        r = CloseSocket();
        if (r < 0)
            return r;
    }
    r = sceNetGetLocalEtherAddr(mac);
    if (r < 0)
        return r;
    pdp = sceNetAdhocPdpCreate(mac, 12345, 8192, 0);
    if (pdp < 0)
        return r;
    return 1;
}

/* @implements 0x0866a4 us _ZN11CNetSession7SendRawEPKcPvi
   WHAT IT DOES: Sends data to an address on port 12345. */
int CNetSession::SendRaw(const char *to, void *data, int len)
{
    int r;
    if (pdp < 0)
        return 0;
    if (g_adhocControl.GetState() != 5)
        return 0;
    r = sceNetAdhocPdpSend(pdp, to, 12345, data, len, 0, 0);
    if (r < 0)
        return r;
    return 1;
}

/* @implements 0x086744 us _ZN11CNetSession10SendPacketEPKciPvi
   WHAT IT DOES: Sends a packet: the type byte, three 1 bytes, then the data. */
int CNetSession::SendPacket(const char *to, int type, void *data, int len)
{
    sbuf[0] = type;
    sbuf[1] = 1;
    sbuf[2] = 1;
    sbuf[3] = 1;
    memcpy(sbuf + 4, data, len);
    return SendRaw(to, sbuf, len + 4);
}

/* @implements 0x0867b8 us _ZN11CNetSession20SendPacketWithHeaderEPKcijPvi
   WHAT IT DOES: Sends a packet: the type byte, the header's low three bytes high first, then
   the data. */
int CNetSession::SendPacketWithHeader(const char *to, int type, unsigned int header, void *data, int len)
{
    sbuf[0] = type;
    sbuf[1] = header >> 16;
    sbuf[2] = header >> 8;
    sbuf[3] = header;
    memcpy(sbuf + 4, data, len);
    return SendRaw(to, sbuf, len + 4);
}

/* @implements 0x086830 us _ZN11CNetSession10ReceiveRawEPcPtPvPi
   WHAT IT DOES: Receives a packet without waiting: its length, 0 when there is none, or the
   error. */
int CNetSession::ReceiveRaw(char *from, unsigned short *port, void *buf, int *len)
{
    int r;
    if (pdp < 0)
        return 0;
    if (g_adhocControl.GetState() != 5)
        return 0;
    r = sceNetAdhocPdpRecv(pdp, from, port, buf, len, 0, 1);
    if (r == (int)0x80410715) {
        *len = 0;
        return 0;
    }
    if (r == (int)0x80410709) {
        *len = 0;
        return 0;
    }
    if (r < 0)
        return r;
    return *len;
}

/* @implements 0x086908 us _ZN11CNetSession11CloseSocketEv
   WHAT IT DOES: Closes the PDP socket. */
int CNetSession::CloseSocket()
{
    int r = 0;
    if (pdp >= 0) {
        r = sceNetAdhocPdpDelete(pdp, 0);
        if (r < 0) {
            pdp = -1;
            return r;
        }
        pdp = -1;
        r = 1;
    }
    return r;
}

/* @implements 0x086968 us _ZN11CNetSession20BroadcastMemberTableEv
   WHAT IT DOES: Broadcasts the member table (type 0): every member's entry.
   HOW: a zero header word, then the entries present, packed; the packet length is also the
   place the next entry goes to.
   WAITS: no
   entry: none; exit: SendRaw's result */
int CNetSession::BroadcastMemberTable()
{
    int i, len = 4;
    sbuf[0] = 0;
    sbuf[1] = 0;
    sbuf[2] = 0;
    sbuf[3] = 0;
    for (i = 0; i < 8; i++) {
        if (!ent[i].present)
            continue;
        memcpy(&sbuf[len], &ent[i], sizeof(Entry));
        len += sizeof(Entry);
    }
    return SendRaw(g_broadcastMac, sbuf, len);
}

/* @implements 0x086a60 us _ZN11CNetSession14SendGamePacketEPKciPvi
   WHAT IT DOES: Sends a game packet (type 5) with its header. */
int CNetSession::SendGamePacket(const char *to, int header, void *data, int len)
{
    return SendPacketWithHeader(to, 5, header, data, len);
}

/* @implements 0x086a8c us _ZN11CNetSession20BroadcastMemberEntryEv
   WHAT IT DOES: Broadcasts this console's member entry (type 2). */
int CNetSession::BroadcastMemberEntry()
{
    return SendPacket(g_broadcastMac, 2, &ent[0], sizeof(Entry));
}

/* @implements 0x086ab8 us _ZN11CNetSession20BroadcastMemberStateEv
   WHAT IT DOES: Broadcasts this console's member state (type 4). */
int CNetSession::BroadcastMemberState()
{
    StatePacket p;
    p.colours = ent[0].colours;
    p.status = ent[0].status;
    p.car = ent[0].car;
    return SendPacket(g_broadcastMac, 4, &p, sizeof p);
}

/* @implements 0x086afc us _ZN11CNetSession19AnnounceMemberEntryEv
   WHAT IT DOES: Broadcasts this console's member entry, at most once every 180 frames (a
   later request is flagged for StepMemberThrottle). */
int CNetSession::AnnounceMemberEntry()
{
    if (memberThrottle) {
        memberPending = 1;
        return 1;
    }
    memberThrottle = 180;
    memberPending = 0;
    return BroadcastMemberEntry();
}

/* @implements 0x086b40 us _ZN11CNetSession19AnnounceMemberStateEv
   WHAT IT DOES: Broadcasts this console's member state, at most once every 180 frames. */
int CNetSession::AnnounceMemberState()
{
    if (memberThrottle) {
        memberPending = 1;
        return 1;
    }
    memberThrottle = 180;
    memberPending = 0;
    return BroadcastMemberState();
}

/* @implements 0x086b84 us _ZN11CNetSession22BroadcastSessionRecordEv
   WHAT IT DOES: Broadcasts the session record (type 1). */
int CNetSession::BroadcastSessionRecord()
{
    return SendPacket(g_broadcastMac, 1, &self, sizeof self);
}

/* @implements 0x086bb0 us _ZN11CNetSession22BroadcastSessionStatusEv
   WHAT IT DOES: Broadcasts the session status (type 3). */
int CNetSession::BroadcastSessionStatus()
{
    char p[2];
    p[0] = self.sessionStatus;
    p[1] = self.team;
    return SendPacket(g_broadcastMac, 3, p, 2);
}

/* @implements 0x086bec us _ZN11CNetSession15UpdateHelloDataEv
   WHAT IT DOES: As a listening host, sets the matching hello data to the session record (or
   none).
   HOW: the record while members are taken, else no data; each arm makes its own call.
   WAITS: no
   entry: none; exit: 1 set, 0 not listening, or the library's error */
int CNetSession::UpdateHelloData()
{
    int r;
    if (state != 8)
        return 0;
    if (!accepting) {
        r = sceNetAdhocMatchingSetHelloOpt(matching, 0, 0);
        if (r < 0)
            return r;
        return 1;
    }
    r = sceNetAdhocMatchingSetHelloOpt(matching, sizeof self, &self);
    if (r < 0)
        return r;
    return 1;
}

/* @draft 0x086c50 us _ZN11CNetSession21AnnounceSessionRecordEv
   WHAT IT DOES: Updates the hello data and broadcasts the session record, at most once every
   180 frames.
   Remaining difference: 7 words, registers only: retail has 5000000 in v1 and recordThrottle in
   v0. Here the load is the first insn after the call (the li 180 between them is moved back to
   its use), so it avoids v0. Setting the timer before the flag did not grade better. */
int CNetSession::AnnounceSessionRecord()
{
    UpdateHelloData();
    if (recordThrottle) {
        recordPending = 1;
        broadcastTimer = 5000000;
        return 1;
    }
    recordThrottle = 180;
    recordPending = 0;
    return BroadcastSessionRecord();
}

/* @implements 0x086cb4 us _ZN11CNetSession21AnnounceSessionStatusEv
   WHAT IT DOES: Updates the hello data and broadcasts the session status, at most once every
   180 frames. */
int CNetSession::AnnounceSessionStatus()
{
    UpdateHelloData();
    if (recordThrottle) {
        recordPending = 1;
        return 1;
    }
    recordThrottle = 180;
    recordPending = 0;
    return BroadcastSessionStatus();
}

/* @draft 0x086d0c us _ZN11CNetSession18ReceiveMemberTableEPcS0_j
   WHAT IT DOES: A client takes the member table from its host: rebuilds its table from the
   entries, takes its own number, and announces itself again if its entry differs.
   HOW: only a whole number of entries, at most 8, from the host is taken; the other members
   are marked absent and each entry that is not this console's goes into a free one.
   WAITS: no
   entry: from the sender's address, data and len the packet; exit: none
   Remaining difference: 2 words: the loop's count is copied before the address of this console's
   mac is taken (s3), retail after it. Counting up to n does not turn into a down-counter. */
void CNetSession::ReceiveMemberTable(char *from, char *data, unsigned int len)
{
    int n, i;
    if (mode == 0)
        return;
    if (!self.hostFlag)
        return;
    if (memcmp(from, self.mac, 6) != 0)
        return;
    n = len / sizeof(Entry);
    if ((len % sizeof(Entry) != 0) | (n > 8))
        return;
    for (i = 1; i < 8; i++)
        ent[i].present = 0;
    Entry *e = (Entry *)data;
    if (n == 0)
        return;
    for (int left = n; left; left--, e++) {
        if (memcmp(ent[0].mac, e->mac, 6) == 0) {
            ent[0].number = e->number;
            if (memcmp(&ent[0], e, sizeof(Entry)) != 0)
                BroadcastMemberEntry();
        } else {
            Entry *f = FindFreeMember();
            if (f)
                *f = *e;
        }
    }
}

/* @implements 0x086e8c us _ZN11CNetSession18ReceiveMemberEntryEPcS0_i
   WHAT IT DOES: Takes a member's entry (type 2) into the table. */
void CNetSession::ReceiveMemberEntry(char *from, char *data, int len)
{
    int i;
    if (len != 40)
        return;
    for (i = 1; i < 8; i++) {
        if (ent[i].present && memcmp(ent[i].mac, from, 6) == 0) {
            memcpy(&ent[i], data, 40);
            return;
        }
    }
}

/* @implements 0x086fa8 us _ZN11CNetSession18ReceiveMemberStateEPcS0_i
   WHAT IT DOES: Takes a member's state (type 4) into the table. */
void CNetSession::ReceiveMemberState(char *from, char *data, int len)
{
    int i;
    if (len != 8)
        return;
    for (i = 1; i < 8; i++) {
        if (ent[i].present && memcmp(ent[i].mac, from, 6) == 0) {
            ent[i].status = data[4];
            ent[i].car = data[5];
            ent[i].colours = *(int *)data;
            return;
        }
    }
}

/* @implements 0x08704c us _ZN11CNetSession20ReceiveSessionRecordEPcS0_i
   WHAT IT DOES: Takes the host's session record (type 1). */
void CNetSession::ReceiveSessionRecord(char *from, char *data, int len)
{
    if (len == 28)
        memcpy(&self, data, 28);
}

/* @implements 0x0870e8 us _ZN11CNetSession20ReceiveSessionStatusEPcS0_i
   WHAT IT DOES: Takes the host's session status (type 3). */
void CNetSession::ReceiveSessionStatus(char *from, char *data, int len)
{
    if (len == 2) {
        SetSessionStatus(data[0]);
        self.team = data[1];
    }
}

/* @implements 0x087130 us _ZN11CNetSession18ReceiveAndDispatchEv
   WHAT IT DOES: Receives one packet and hands it on by its type (0 member table, 1 session
   record, 2 member entry, 3 session status, 4 member state, 5 game packet), ignoring
   consoles that are neither members nor the host; returns 0 when there was none. */
int CNetSession::ReceiveAndDispatch()
{
    char from[8];
    unsigned short port = 0;
    int len = 512;
    int r, i, known;
    r = ReceiveRaw(from, &port, rbuf, &len);
    if (r <= 0)
        return r;
    known = 0;
    for (i = 0; i < 8; i++) {
        if (ent[i].present && memcmp(ent[i].mac, from, 6) == 0) {
            known = 1;
            break;
        }
    }
    if (memcmp(self.mac, from, 6) == 0)
        known = 1;
    if (!known)
        return 1;
    int type = rbuf[0];
    int header = (((rbuf[1] << 8) + rbuf[2]) << 8) + rbuf[3];
    switch (type) {
    case 0:
        ReceiveMemberTable(from, rbuf + 4, len - 4);
        break;
    case 1:
        ReceiveSessionRecord(from, rbuf + 4, len - 4);
        break;
    case 2:
        ReceiveMemberEntry(from, rbuf + 4, len - 4);
        break;
    case 3:
        ReceiveSessionStatus(from, rbuf + 4, len - 4);
        break;
    case 4:
        ReceiveMemberState(from, rbuf + 4, len - 4);
        break;
    case 5:
        ReceiveGamePacket(&g_gamePacketProc, from, header, rbuf + 4, len - 4);
        break;
    case 6:
        break;
    }
    return 1;
}

/* @implements 0x0872fc us _ZN11CNetSession15GetPoolMaxAllocEv
   WHAT IT DOES: Returns the matching library's largest pool allocation. */
int CNetSession::GetPoolMaxAlloc()
{
    return sceNetAdhocMatchingGetPoolMaxAlloc();
}

/* @implements 0x087318 us _ZN11CNetSession5StartEiP3RecP5Entry
   WHAT IT DOES: Starts a session as host (mode 0) or client with the given session record
   and member entry: clears everything, makes the entry member 0, and brings ad hoc
   networking up (or starts matching at once when it is already up). */
int CNetSession::Start(int m, Rec *r, Entry *e)
{
    int i;
    Clear();
    mode = m;
    self = *r;
    self.memberCount = 1;
    for (i = 0; i < 8; i++) {
        ent[i].present = 0;
        ent[i].number = -1;
    }
    ent[0] = *e;
    ent[0].present = 1;
    ent[0].gap = ent[0].time = -1;
    ent[0].distance = 0;
    hostTimer = 0;
    ResetTimers();
    if (g_adhocControl.GetState() == 5)
        return StartMatching();
    SetState(1);
    g_adhocControl.BringUp();
    return 1;
}

/* @implements 0x08748c us _ZN11CNetSession13StartMatchingEv
   WHAT IT DOES: Starts matching: opens the socket, creates the semaphore, initialises the
   matching library and creates and starts the context (host or client); the host then
   listens (state 8), a client looks for hosts (state 2). A failure ends the session.
   The host and the client branch each make their own Create call. */
int CNetSession::StartMatching()
{
    int r;
    accepting = 1;
    if (running)
        return 0;
    ForgetHostsSeen();
    ClearJoinRequests();
    ClearOtherMembers();
    broadcastTimer = 0;
    sceNetGetLocalEtherAddr(ent[0].mac);
    r = OpenSocket();
    if (r < 0)
        goto fail;
    if (sema < 0) {
        r = sceKernelCreateSema("NPI", 0, 1, 255, 0);
        if (r < 0)
            goto fail;
        sema = r;
    }
    r = sceNetAdhocMatchingInit(0x8000);
    if (r < 0)
        goto fail;
    matchingInited = 1;
    if (mode == 0) {
        self.hostFlag = 1;
        ent[0].number = 0;
        sceNetGetLocalEtherAddr(self.mac);
        r = sceNetAdhocMatchingCreate(1, 8, 1, 16384, 1000000, 5000000, 6, 500000, MatchingEventHandler);
    } else {
        self.hostFlag = 0;
        r = sceNetAdhocMatchingCreate(2, 8, 1, 16384, 1000000, 5000000, 6, 500000, MatchingEventHandler);
    }
    if (r < 0)
        goto fail;
    matching = r;
    r = sceNetAdhocMatchingStart(matching, 17, 16384, 16, 16384, 28, &self);
    if (r < 0)
        goto fail;
    running = 1;
    if (mode == 0) {
        SetMemberStatus(1);
        SetState(8);
    } else {
        SetState(2);
    }
    return 1;
fail:
    End();
    SetState(10);
    return r;
}

/* @implements 0x087648 us _ZN11CNetSession12StopMatchingEv
   WHAT IT DOES: Stops the matching context. */
int CNetSession::StopMatching()
{
    int r;
    if (!running)
        return 1;
    running = 0;
    r = sceNetAdhocMatchingStop(matching);
    if (r < 0)
        return r;
    return 1;
}

/* @implements 0x087688 us _ZN11CNetSession16MeasureFrameTimeEv
   WHAT IT DOES: Measures the time since the last call. */
void CNetSession::MeasureFrameTime()
{
    int t = sceKernelGetSystemTimeLow();
    if (last)
        dt = t - last;
    last = t;
}

/* @implements 0x0876c4 us _ZN11CNetSession18StepRecordThrottleEv
   WHAT IT DOES: A client's announce throttle: sends a held back session record when the wait
   runs out. */
void CNetSession::StepRecordThrottle()
{
    if (mode)
        return;
    if (recordThrottle > 0 && --recordThrottle == 0 && recordPending) {
        recordThrottle = 180;
        recordPending = 0;
        BroadcastSessionRecord();
    }
}

/* @implements 0x087718 us _ZN11CNetSession18StepMemberThrottleEv
   WHAT IT DOES: Sends a held back member entry when the wait runs out. */
void CNetSession::StepMemberThrottle()
{
    if (memberThrottle > 0 && --memberThrottle == 0 && memberPending) {
        memberThrottle = 180;
        memberPending = 0;
        BroadcastMemberEntry();
    }
}

/* @implements 0x087760 us _ZN11CNetSession11EndIfClosedEv
   WHAT IT DOES: Ends the session when its status is 9 (closed). */
int CNetSession::EndIfClosed()
{
    if (GetSessionStatus() == 9) {
        End();
        return 1;
    }
    return 0;
}

/* @implements 0x0877a8 us _ZN11CNetSession9WatchHostEb
   WHAT IT DOES: A client's watch on the host: while the matching library lists the host and
   this console, the timers are reset; when either is missing for 30 s (or 1 s for the host
   when asked) the session ends (state 9). */
int CNetSession::WatchHost(bool quick)
{
    Member buf[16];
    int k = quick ? 1000000 : 30000000;
    int r;
    if (!running)
        return 0;
    r = GetMatchingMembers(buf);
    if (r < 0)
        return r;
    if (MemberListHasMac(buf, self.mac))
        hostTimer = 1000000;
    else if ((hostTimer -= dt) < 0) {
        End();
        hostTimer = 30000000;
        SetState(9);
        return 1;
    }
    if (MemberListHasMac(buf, ent[0].mac))
        timer[0] = k;
    else if ((timer[0] -= dt) < 0) {
        End();
        timer[0] = 30000000;
        SetState(9);
        return 1;
    }
    return 1;
}

/* @draft 0x0878b4 us _ZN11CNetSession18HandleJoinRequestsEv
   WHAT IT DOES: The host's join requests: accepts the first one queued while listening with
   room, else refuses it; closes the session when the table is full and reopens it when
   there is room again.
   HOW: one request a frame. A session not running, one that does not take members and a full
   table each make their own refusal.
   WAITS: no
   entry: none; exit: 1
   Remaining difference: 7 words, 296 bytes against 292: the address set at the head of the shared
   refusal stays, though every branch to it sets that address in its slot. In retail the full table's
   refusal had its own address (from s1), the other two one from s0. An address taken before the
   test of the free member, with or without early returns, loses the second pointer (71 words). */
int CNetSession::HandleJoinRequests()
{
    int i;
    for (i = 0; i < 4; i++) {
        if (req[i].present) {
            if (running) {
                if (accepting) {
                    Entry *place = FindFreeMember();
                    if (place) {
                        AcceptJoinRequest(&req[i]);
                        NumberMembers();
                        UpdateHelloData();
                        broadcastTimer = 0;
                    } else {
                        RefuseJoinRequest(&req[i]);
                    }
                } else {
                    RefuseJoinRequest(&req[i]);
                }
            } else {
                RefuseJoinRequest(&req[i]);
            }
            return 1;
        }
    }
    if (accepting && CountMembers() >= 8)
        StopTakingMembers(0);
    if (!accepting && !closedByHost && CountMembers() < 8)
        ResumeTakingMembers();
    return 1;
}

/* @implements 0x0879d8 us _ZN11CNetSession12WatchMembersEv
   WHAT IT DOES: The host's watch on its members: one the matching library no longer lists
   for 30 s is dropped and the members renumbered. */
int CNetSession::WatchMembers()
{
    Member buf[16];
    int i, r;
    if (!running)
        return 0;
    r = GetMatchingMembers(buf);
    if (r < 0)
        return r;
    for (i = 1; i < 8; i++) {
        if (ent[i].present) {
            if (MemberListHasMac(buf, ent[i].mac))
                timer[i] = 1000000;
            else if ((timer[i] -= dt) < 0) {
                timer[i] = 30000000;
                ent[i].present = 0;
                NumberMembers();
                broadcastTimer = 0;
            }
        }
    }
    return 1;
}

/* @implements 0x087ac4 us _ZN11CNetSession17StopTakingMembersEb
   WHAT IT DOES: The host stops taking members (status 2): no hello data. */
int CNetSession::StopTakingMembers(bool v)
{
    int r;
    if (mode != 0)
        return 0;
    closedByHost = v;
    accepting = 0;
    if (state < 2)
        return 0;
    if (state >= 9)
        return 0;
    if (g_adhocControl.GetState() != 5)
        return 0;
    r = sceNetAdhocMatchingSetHelloOpt(matching, 0, 0);
    if (r < 0)
        return r;
    SetSessionStatus(2);
    return BroadcastSessionRecord();
}

/* @draft 0x087b68 us _ZN11CNetSession19ResumeTakingMembersEv
   WHAT IT DOES: The host takes members again (status 0): the session record as hello data.
   HOW: the flags are set in any state; the rest only while matching runs (states 2 to 8) and
   ad hoc networking is connected.
   WAITS: no
   entry: none; exit: 0 not running, or the broadcast's result
   Remaining difference: 8 words, registers only: the result is in a1 and the state < 9 flag in
   v0, retail a2 and a1. Here the flag is computed after the accepting store, when v0 is free
   again; in retail v0 still holds the constant 1. */
int CNetSession::ResumeTakingMembers()
{
    accepting = 1;
    closedByHost = 0;
    if (state < 2)
        return 0;
    if (state >= 9)
        return 0;
    if (g_adhocControl.GetState() != 5)
        return 0;
    UpdateHelloData();
    SetSessionStatus(0);
    return BroadcastSessionRecord();
}

/* @implements 0x087bf4 us _ZN11CNetSession17JoinedClientFrameEv
   WHAT IT DOES: A joined client's frame: watches the host, and once the table it holds has
   as many members as the session record and the matching library lists them all, marks
   itself ready (status 1) and goes on to state 6. */
int CNetSession::JoinedClientFrame()
{
    Member buf[16];
    Member *p;
    int n;
    StepMemberThrottle();
    WatchHost(0);
    if (EndIfClosed())
        return 1;
    if (!self.hostFlag)
        return 0;
    if (CountMembers() != self.memberCount)
        return 0;
    if (GetMatchingMembers(buf) < 0)
        return 0;
    n = 0;
    p = buf;
    do {
        p = p->next;
        n++;
    } while (p);
    if (self.memberCount != n)
        return 0;
    SetMemberStatus(1);
    AnnounceMemberState();
    SetState(6);
    return 0;
}

/* @implements 0x087cb4 us _ZN11CNetSession5LeaveEv
   WHAT IT DOES: Leaves the session (state 9) while connected. */
int CNetSession::Leave()
{
    if (g_adhocControl.GetState() == 5) {
        End();
        SetState(9);
    }
    return 1;
}

/* @implements 0x087d0c us _ZN11CNetSession12WaitForAdhocEv
   WHAT IT DOES: Waits for ad hoc networking to come up: starts matching once connected, and
   fails on the states that cannot lead there.
   HOW: once the scan is done (3) a host needs its group to be free and a client needs it to
   exist, else the session goes to state 11 or 12.
   WAITS: no
   entry: none; exit: 1, or StartMatching's result */
int CNetSession::WaitForAdhoc()
{
    switch (g_adhocControl.GetState()) {
    case 3:
        if (mode == 0) {
            if (g_adhocControl.GetScanCount() > 0)
                SetState(11);
            else
                g_adhocControl.JoinGroup();
        } else if (mode == 1) {
            if (g_adhocControl.GetScanCount() > 0)
                g_adhocControl.JoinGroup();
            else
                SetState(12);
        }
    case 2:
    case 4:
        return 1;
    case 0:
    case 1:
        break;
    case 5:
        return StartMatching();
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
        End();
        break;
    }
    SetState(10);
    return 1;
}

/* @implements 0x087e08 us _ZN11CNetSession11ClientFrameEv
   WHAT IT DOES: A client's frame in the session. */
int CNetSession::ClientFrame()
{
    StepMemberThrottle();
    WatchHost(1);
    EndIfClosed();
    return 1;
}

/* @implements 0x087e44 us _ZN11CNetSession9HostFrameEv
   WHAT IT DOES: The host's frame in the session: throttled announcements, join requests, the
   member watch, and every 5 s the session record and table for everyone. */
int CNetSession::HostFrame()
{
    StepRecordThrottle();
    StepMemberThrottle();
    HandleJoinRequests();
    WatchMembers();
    if ((broadcastTimer -= dt) < 0) {
        if (CountMembers() >= 2) {
            BroadcastSessionRecord();
            BroadcastMemberTable();
        }
        UpdateHelloData();
        broadcastTimer = 5000000;
    }
    EndIfClosed();
    return 1;
}

/* @implements 0x087ee8 us _ZN11CNetSession17WaitForJoinAnswerEv
   WHAT IT DOES: Waits for the join answer; gives up (state 4) when the wait runs out. */
int CNetSession::WaitForJoinAnswer()
{
    if ((hostTimer -= dt) < 0) {
        SetState(4);
        hostTimer = 0;
    }
    return 1;
}

/* @implements 0x087f34 us NetSessionFrame
   WHAT IT DOES: The session's frame: follows ad hoc networking (ending the session on a
   failure), takes every packet received, then runs the state's step.
   HOW: the idle and failed states are dealt with first, leaving (9) ahead of them; the
   others need ad hoc networking in its states 2 to 5.
   WAITS: no
   entry: none; exit: the step's result, 1 where there is none */
int CNetSession::NetSessionFrame()
{
    g_adhocControl.Update();
    switch (state) {
    case 9:
        return Leave();
    case 10:
        if (g_adhocControl.GetState() == 8 || g_adhocControl.GetState() == 11) {
            End();
            return 1;
        }
        return 1;
    case 0:
    case 11:
    case 12:
        return 1;
    }
    MeasureFrameTime();
    if (g_adhocControl.GetState() == 8) {
        End();
        return 1;
    }
    if (g_adhocControl.GetState() == 11) {
        if (g_netSession.state != 10) {
            End();
            SetState(10);
            return 1;
        }
    }
    if (g_adhocControl.GetState() != 2 && g_adhocControl.GetState() != 3
        && g_adhocControl.GetState() != 4 && g_adhocControl.GetState() != 5) {
        End();
        SetState(10);
        return 1;
    }
    while (ReceiveAndDispatch() > 0)
        ;
    switch (state) {
    case 1:
        return WaitForAdhoc();
    case 3:
        return WaitForJoinAnswer();
    case 5:
        return JoinedClientFrame();
    case 6:
        return ClientFrame();
    case 8:
        return HostFrame();
    }
    return 1;
}

/* @implements 0x088138 us _ZN11CNetSession3EndEv
   WHAT IT DOES: Ends the session: closes the socket, stops and deletes the matching context,
   ends the matching library, deletes the semaphore, empties the table and takes ad hoc
   networking down. */
void CNetSession::End()
{
    CloseSocket();
    StopMatching();
    if (matching > 0) {
        sceNetAdhocMatchingDelete(matching);
        matching = 0;
    }
    if (matchingInited) {
        sceNetAdhocMatchingTerm();
        matchingInited = 0;
    }
    if (sema >= 0) {
        ReleaseSemaphore('9');
        sceKernelDeleteSema(sema);
        sema = -1;
    }
    SetState(0);
    self.memberCount = 1;
    mode = 0;
    ClearOtherMembers();
    g_adhocControl.ShutDown();
}

/* @implements 0x0881ec us _ZN11CNetSession14EndWithFailureEv
   WHAT IT DOES: Ends the session in the failure state 10. */
void CNetSession::EndWithFailure()
{
    End();
    SetState(10);
}

/* @implements 0x08821c us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, constructs the session object; at exit, destroys it. */

/* @implements 0x088290 us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x0882b0 us _GLOBAL__D_
   WHAT IT DOES: The exit entry for this file's static data. */
