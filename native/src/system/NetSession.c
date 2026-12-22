/* The session of a wireless race. One machine hosts (mode 0) and the others join it (mode 1). The
   host keeps the table of players (entry 0 is itself), numbers them, and sends the table, its own
   state and the session's record to everyone. The clients ask to join, follow the host's table and
   end the session when the host is no longer heard.

   The network's events come from os_net_poll on the game's own thread, so the lock the original
   held around them has no use here. */
#include <string.h>
#include "system/AdhocControl.h"
#include "system/GamePacketProc.h"
#include "system/NetSession.h"

enum { MODE_HOST = 0, MODE_CLIENT = 1 };
enum {
    NET_NONE = 0, NET_LINKING = 1, NET_LOOKING = 2, NET_ASKING = 3, NET_REFUSED = 4, NET_ACCEPTED = 5,
    NET_JOINED = 6, NET_HOSTING = 8, NET_OVER = 9, NET_FAILED = 10,
    NET_GROUP_TAKEN = 11,               /* a host found somebody's group already there */
    NET_NO_GROUP = 12                   /* a client found none */
};
enum { SILENT_LONG = 30000000, SILENT_SHORT = 1000000, TABLE_EVERY = 5000000 };         /* microseconds */
enum { ANNOUNCE_EVERY = 180 };          /* ticks */
enum { PACKET_TABLE, PACKET_RECORD, PACKET_ENTRY, PACKET_STATUS, PACKET_STATE, PACKET_GAME };
enum { LISTED = 16 };                   /* the most members asked for */

CNetSession g_netSession;
const uint8_t g_broadcastMac[6] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };

static bool SameMac(const uint8_t *a, const uint8_t *b)
{
    return memcmp(a, b, 6) == 0;
}

static bool Linked(void)
{
    return CAdhocControl_GetState(&g_adhocControl) == ADHOC_CONNECTED;
}

/* @from 0x085344
   Whether a machine is in a list of members. */
int MemberListHasMac(const OsNetId *members, int n, const uint8_t *mac)
{
    int i;

    for (i = 0; i < n; i++)
        if (SameMac(members[i].b, mac))
            return 1;
    return 0;
}

/* @from 0x0853a0 0x0853bc 0x08821c 0x088290 */
void CNetSession_Init(CNetSession *self)
{
    CNetSession_Clear(self);
}

/* @from 0x0853d8 0x0853e0 0x0882b0
   Nothing to release. */
void CNetSession_Fini(CNetSession *self)
{
    (void)self;
}

static void ResetTimers(CNetSession *self)
{
    int i;

    for (i = 0; i < NET_MEMBERS; i++)
        self->timer[i] = SILENT_LONG;
}

/* @from 0x0853e8
   No session: the host's mode, no socket, every timer at its start, no players. */
void CNetSession_Clear(CNetSession *self)
{
    int i;

    memset(self, 0, sizeof *self);
    self->matchingInited = 1;
    self->sema = -1;
    self->matching = -1;
    self->accepting = 1;
    self->pdp = -1;
    ResetTimers(self);
    for (i = 0; i < NET_MEMBERS; i++)
        self->ent[i].number = -1;
}

/* @from 0x0854ec */
void CNetSession_SetState(CNetSession *self, int s)
{
    self->state = s;
}

/* @from 0x0854f4
   This machine's status in the table. */
void CNetSession_SetMemberStatus(CNetSession *self, char v)
{
    self->ent[0].status = v;
}

/* @from 0x0854fc
   The session's status. */
void CNetSession_SetSessionStatus(CNetSession *self, char v)
{
    self->self.sessionStatus = v;
}

/* @from 0x085504 */
char CNetSession_GetMemberStatus(CNetSession *self)
{
    return self->ent[0].status;
}

/* @from 0x08550c */
char CNetSession_GetSessionStatus(CNetSession *self)
{
    return self->self.sessionStatus;
}

/* @from 0x085514 */
void CNetSession_Fail(CNetSession *self)
{
    self->state = NET_FAILED;
}

/* @from 0x085530 */
void CNetSession_FailOnError(CNetSession *self, int error)
{
    (void)error;
    self->state = NET_FAILED;
}

/* ---- the events of the matching ---- */

/* @from 0x08554c */
void MatchingEventHandler(int id, int event, uint8_t *mac, int optlen, void *opt)
{
    CNetSession_HandleMatchingEvent(&g_netSession, id, event, mac, optlen, opt);
}

/* @from 0x085590 */
void CNetSession_HandleMatchingEvent(CNetSession *self, int id, int event, uint8_t *mac,
        int optlen, void *opt)
{
    if (self->mode == MODE_HOST)
        CNetSession_HostHandleMatchingEvent(self, id, event, mac, optlen, opt);
    else
        CNetSession_ClientHandleMatchingEvent(self, id, event, mac, optlen, opt);
}

/* @from 0x085638
   The host's: a request to join is queued; a member that leaves, falls silent or says goodbye goes
   out of the table and the others are numbered anew. */
void CNetSession_HostHandleMatchingEvent(CNetSession *self, int id, int event, uint8_t *mac,
        int optlen, void *opt)
{
    NetEntry *e, asked;

    (void)id;
    switch (event) {
    case OS_MATCH_EV_REQUEST:
        if (optlen != (int)sizeof asked)
            break;
        memcpy(&asked, opt, sizeof asked);
        e = CNetSession_FindJoinRequestSlot(self, &asked);
        if (e)
            *e = asked;
        break;
    case OS_MATCH_EV_LEAVE:
    case OS_MATCH_EV_TIMEOUT:
    case OS_MATCH_EV_BYE:
        e = CNetSession_FindMemberByMac(self, mac, 0);
        if (e) {
            e->present = 0;
            CNetSession_NumberMembers(self);
            self->broadcastTimer = 0;
        }
        break;
    }
}

/* @from 0x08570c
   A client's: hosts that show themselves are listed or forgotten, the host putting this machine out
   ends the session, a refusal or acceptance answers the request, and a host that is gone is no
   longer joined. */
void CNetSession_ClientHandleMatchingEvent(CNetSession *self, int id, int event, uint8_t *mac,
        int optlen, void *opt)
{
    NetRecord *r, shown;
    NetEntry *e;

    (void)id;
    switch (event) {
    case OS_MATCH_EV_HELLO:
        if (optlen == 0) {
            CNetSession_ForgetHostSeenByMac(self, mac);
        } else if (optlen == (int)sizeof shown) {
            memcpy(&shown, opt, sizeof shown);
            r = CNetSession_FindHostSeenSlot(self, &shown);
            if (r)
                *r = shown;
        }
        break;
    case OS_MATCH_EV_LEAVE:
        if (SameMac(self->self.mac, mac))
            self->state = NET_OVER;
        break;
    case OS_MATCH_EV_DENY:
        self->self.hostFlag = 0;
        self->state = NET_REFUSED;
        break;
    case OS_MATCH_EV_ACCEPT:
        self->hostTimer = SILENT_LONG;
        if (optlen == (int)sizeof self->self)
            memcpy(&self->self, opt, sizeof self->self);
        self->self.hostFlag = 1;
        self->state = NET_ACCEPTED;
        break;
    case OS_MATCH_EV_TIMEOUT:
    case OS_MATCH_EV_BYE:
        if (SameMac(self->self.mac, mac)) {
            self->self.hostFlag = 0;
            e = CNetSession_FindMemberByMac(self, mac, 0);
            if (e)
                e->present = 0;
        }
        break;
    }
}

/* ---- the table of players ---- */

/* @from 0x0858a8
   Empties the table but for this machine. */
void CNetSession_ClearOtherMembers(CNetSession *self)
{
    int i;

    for (i = 1; i < NET_MEMBERS; i++) {
        memset(&self->ent[i], 0, sizeof self->ent[i]);
        self->ent[i].number = -1;
    }
}

/* @from 0x0858f4
   A free entry, never the first; NULL when the table is full. */
NetEntry *CNetSession_FindFreeMember(CNetSession *self)
{
    int i;

    for (i = 1; i < NET_MEMBERS; i++)
        if (!self->ent[i].present)
            return &self->ent[i];
    return NULL;
}

/* @from 0x085928
   The host seen with that address, or NULL. */
NetRecord *CNetSession_FindHostSeenByMac(CNetSession *self, const uint8_t *mac)
{
    int i;

    for (i = 0; i < RR_COUNT(self->pend); i++)
        if (self->pend[i].hostFlag && SameMac(self->pend[i].mac, mac))
            return &self->pend[i];
    return NULL;
}

/* @from 0x0859b4 */
int CNetSession_CountMembers(CNetSession *self)
{
    int i, n = 0;

    for (i = 0; i < NET_MEMBERS; i++)
        n += self->ent[i].present != 0;
    return n;
}

/* @from 0x0859e0
   Numbers the players: this machine 0, the others from 1 on in the table's order, and keeps their
   count in the session's record. */
void CNetSession_NumberMembers(CNetSession *self)
{
    int i, n = 1;

    self->ent[0].number = 0;
    for (i = 1; i < NET_MEMBERS; i++)
        self->ent[i].number = (char)(self->ent[i].present ? n++ : -1);
    self->self.memberCount = (uint8_t)n;
}

/* @from 0x085a1c
   The player with that number, or NULL. */
NetEntry *CNetSession_FindMemberByNumber(CNetSession *self, int n)
{
    int i;

    for (i = 0; i < NET_MEMBERS; i++)
        if (self->ent[i].present && n == self->ent[i].number)
            return &self->ent[i];
    return NULL;
}

/* @from 0x085a58
   The index of the other player with that number, or -1. */
int CNetSession_FindOtherMemberIndex(CNetSession *self, int n)
{
    int i;

    for (i = 1; i < NET_MEMBERS; i++)
        if (self->ent[i].present && n == self->ent[i].number)
            return i;
    return -1;
}

/* @from 0x085a9c
   The player with that address, this machine only when asked; or NULL. */
NetEntry *CNetSession_FindMemberByMac(CNetSession *self, const uint8_t *mac, uint8_t withSelf)
{
    int i;

    for (i = withSelf ? 0 : 1; i < NET_MEMBERS; i++)
        if (self->ent[i].present && SameMac(mac, self->ent[i].mac))
            return &self->ent[i];
    return NULL;
}

/* ---- the hosts a client sees ---- */

/* @from 0x085b28 */
void CNetSession_ForgetHostsSeen(CNetSession *self)
{
    memset(self->pend, 0, sizeof self->pend);
}

/* @from 0x085b64
   The place of the host in r, else a free one, else NULL. */
NetRecord *CNetSession_FindHostSeenSlot(CNetSession *self, NetRecord *r)
{
    int i;

    for (i = 0; i < RR_COUNT(self->pend); i++)
        if (self->pend[i].hostFlag == 1 && SameMac(self->pend[i].mac, r->mac))
            return &self->pend[i];
    for (i = 0; i < RR_COUNT(self->pend); i++)
        if (!self->pend[i].hostFlag)
            return &self->pend[i];
    return NULL;
}

/* @from 0x085c30
   Forgets the host in r; whether it was there. */
int CNetSession_ForgetHostSeen(CNetSession *self, NetRecord *r)
{
    return CNetSession_ForgetHostSeenByMac(self, r->mac);
}

/* @from 0x085cc0
   Forgets the host with that address; whether it was there. */
int CNetSession_ForgetHostSeenByMac(CNetSession *self, const uint8_t *mac)
{
    int i, found = 0;

    for (i = 0; i < RR_COUNT(self->pend); i++) {
        if (self->pend[i].hostFlag == 1 && SameMac(self->pend[i].mac, mac)) {
            self->pend[i].hostFlag = 0;
            found = 1;
        }
    }
    return found;
}

/* ---- who asks to join ---- */

/* @from 0x085d50 */
void CNetSession_ClearJoinRequests(CNetSession *self)
{
    memset(self->req, 0, sizeof self->req);
}

/* @from 0x085d74
   The place of the request from r's machine, else a free one, else NULL. */
NetEntry *CNetSession_FindJoinRequestSlot(CNetSession *self, NetEntry *r)
{
    int i;

    for (i = 0; i < RR_COUNT(self->req); i++)
        if (self->req[i].present == 1 && SameMac(self->req[i].mac, r->mac))
            return &self->req[i];
    for (i = 0; i < RR_COUNT(self->req); i++)
        if (!self->req[i].present)
            return &self->req[i];
    return NULL;
}

/* @from 0x085e30
   Takes the request from r's machine out; whether there was one. */
int CNetSession_RemoveJoinRequest(CNetSession *self, NetEntry *r)
{
    int i;

    if (!r)
        return 0;
    for (i = 0; i < RR_COUNT(self->req); i++) {
        if (self->req[i].present == 1 && SameMac(self->req[i].mac, r->mac)) {
            self->req[i].present = 0;
            return 1;
        }
    }
    return 0;
}

/* @from 0x085f90
   Asks the host in r to let this machine join; r without its flag means going back to the hosts.
   Returns 1 when asked, 0 when it cannot be now, or the network's error. */
int CNetSession_RequestJoin(CNetSession *self, NetRecord *r)
{
    int ret;

    if (!r->hostFlag) {
        self->state = NET_REFUSED;
        return 1;
    }
    if (self->state < NET_LOOKING || self->state >= 7 || !Linked())
        return 0;
    self->state = NET_ASKING;
    self->hostTimer = SILENT_LONG;
    ret = os_match_select(self->matching, r->mac, (int)sizeof self->ent[0], &self->ent[0]);
    if (ret < 0) {
        CNetSession_ForgetHostSeen(self, r);
        return ret;
    }
    CNetSession_ForgetHostSeen(self, r);
    self->self = *r;
    return 1;
}

/* @from 0x0860ac
   Takes the request back. */
int CNetSession_WithdrawJoinRequest(CNetSession *self, NetRecord *r)
{
    int ret;

    if (!r->hostFlag)
        return 1;
    if (self->state < NET_LOOKING || self->state >= 7 || !Linked())
        return 0;
    ret = os_match_cancel(self->matching, r->mac);
    CNetSession_ForgetHostSeen(self, r);
    if (ret < 0)
        return ret;
    self->self.hostFlag = 0;
    self->state = NET_LOOKING;
    return 1;
}

/* @from 0x086170
   The host lets somebody join: the player goes into the table. */
int CNetSession_AcceptJoinRequest(CNetSession *self, NetEntry *r)
{
    NetEntry *e;
    int ret;

    if (!r->present)
        return 1;
    if (self->state != NET_HOSTING || !Linked())
        return 0;
    ret = os_match_select(self->matching, r->mac, (int)sizeof self->self, &self->self);
    if (ret >= 0) {
        e = CNetSession_FindFreeMember(self);
        if (e)
            *e = *r;
        ret = 1;
    }
    CNetSession_RemoveJoinRequest(self, r);
    return ret;
}

/* @from 0x086274
   The host refuses. */
int CNetSession_RefuseJoinRequest(CNetSession *self, NetEntry *r)
{
    int ret;

    if (!r->present)
        return 1;
    if (self->state != NET_HOSTING || !Linked())
        return 0;
    ret = os_match_cancel(self->matching, r->mac);
    CNetSession_RemoveJoinRequest(self, r);
    return ret < 0 ? ret : 1;
}

/* ---- the session's state ---- */

/* @from 0x086324 */
int CNetSession_IsUp(CNetSession *self)
{
    return self->state == NET_JOINED || self->state == NET_HOSTING;
}

/* @from 0x086350
   The members as the matching knows them, at most 16, into buf: how many (none when the session is
   not up), or the network's error. */
int CNetSession_GetMatchingMembers(CNetSession *self, OsNetId *buf)
{
    int n;

    if (self->state != NET_ACCEPTED && self->state != NET_JOINED && self->state != NET_HOSTING)
        return 0;
    if (!Linked())
        return 0;
    n = os_match_members(self->matching, buf, LISTED);
    return n > LISTED ? LISTED : n;
}

/* @from 0x08640c */
bool CNetSession_IsOpenToJoin(CNetSession *self)
{
    if (self->mode == MODE_HOST)
        return self->accepting != 0;
    return self->self.sessionStatus == 0;
}

/* @from 0x086440
   Says that the lobby is open. */
void CNetSession_OpenLobby(CNetSession *self)
{
    self->self.sessionStatus = 5;
    CNetSession_AnnounceSessionStatus(self);
}

/* @from 0x086470
   The host says that the race starts. */
void CNetSession_StartRaceAsHost(CNetSession *self)
{
    if (self->mode != MODE_HOST)
        return;
    self->self.sessionStatus = 4;
    CNetSession_AnnounceSessionStatus(self);
    self->ent[0].status = 4;
    CNetSession_AnnounceMemberState(self);
}

/* @from 0x0864c8 */
bool CNetSession_IsRaceStarting(CNetSession *self)
{
    return self->self.sessionStatus == 4;
}

/* @from 0x0864ec
   Answers that this machine starts the race too. */
void CNetSession_AcknowledgeRaceStart(CNetSession *self)
{
    self->ent[0].status = 4;
    CNetSession_AnnounceMemberState(self);
}

/* @from 0x08651c */
bool CNetSession_HasJoinedHost(CNetSession *self)
{
    return self->self.hostFlag != 0;
}

/* @from 0x086528
   Says that this player is ready, or no longer; 1 when that is known already. */
int CNetSession_SetReady(CNetSession *self, bool b)
{
    if (b) {
        if (self->ent[0].status == 3)
            return 1;
        self->ent[0].status = 3;
    } else {
        if (self->ent[0].status == 0)
            return 1;
        self->ent[0].status = 0;
    }
    return CNetSession_AnnounceMemberEntry(self);
}

/* @from 0x086598
   Whether every player, this one only when asked, has that status. */
int CNetSession_AllMembersHaveStatus(CNetSession *self, int v, uint8_t withSelf)
{
    int i;

    for (i = withSelf ? 0 : 1; i < NET_MEMBERS; i++)
        if (self->ent[i].present && self->ent[i].status != v)
            return 0;
    return 1;
}

/* @from 0x0865e8 */
int CNetSession_AreOthersReady(CNetSession *self)
{
    return CNetSession_AllMembersHaveStatus(self, 3, 0);
}

/* ---- packets ---- */

/* @from 0x086608
   Opens the socket, closing an open one first. */
int CNetSession_OpenSocket(CNetSession *self)
{
    int r;

    if (!Linked())
        return -1;
    if (self->pdp >= 0) {
        r = CNetSession_CloseSocket(self);
        if (r < 0)
            return r;
    }
    self->pdp = os_net_open(NET_PORT);
    return self->pdp < 0 ? 0 : 1;
}

/* @from 0x0866a4
   Sends data to an address: 1, 0 when there is no connection, or the network's error. */
int CNetSession_SendRaw(CNetSession *self, const uint8_t *to, const void *data, int len)
{
    int r;

    if (self->pdp < 0 || !Linked())
        return 0;
    r = os_net_send(self->pdp, to, NET_PORT, data, len);
    return r < 0 ? r : 1;
}

/* @from 0x086744
   Sends a packet: its type, three bytes of 1, then the data. */
int CNetSession_SendPacket(CNetSession *self, const uint8_t *to, int type, const void *data, int len)
{
    return CNetSession_SendPacketWithHeader(self, to, type, 0x010101, data, len);
}

/* @from 0x0867b8
   Sends a packet: its type, the header's low three bytes, the highest first, then the data. */
int CNetSession_SendPacketWithHeader(CNetSession *self, const uint8_t *to, int type,
        uint32_t header, const void *data, int len)
{
    if (len < 0 || len > (int)sizeof self->sbuf - 4)
        return OS_NET_ERR_ARG;
    self->sbuf[0] = (uint8_t)type;
    self->sbuf[1] = (uint8_t)(header >> 16);
    self->sbuf[2] = (uint8_t)(header >> 8);
    self->sbuf[3] = (uint8_t)header;
    memcpy(self->sbuf + 4, data, (size_t)len);
    return CNetSession_SendRaw(self, to, self->sbuf, len + 4);
}

/* @from 0x086830
   Receives a packet without waiting: its length, 0 when there is none, or the network's error. */
int CNetSession_ReceiveRaw(CNetSession *self, uint8_t *from, uint16_t *port, void *buf, int *len)
{
    int r;

    if (self->pdp < 0 || !Linked())
        return 0;
    r = os_net_recv(self->pdp, from, port, buf, len);
    if (r == OS_NET_ERR_NO_DATA) {
        *len = 0;
        return 0;
    }
    return r < 0 ? r : *len;
}

/* @from 0x086908
   Closes the socket: 1, or 0 when none was open. */
int CNetSession_CloseSocket(CNetSession *self)
{
    int r;

    if (self->pdp < 0)
        return 0;
    r = os_net_close(self->pdp);
    self->pdp = -1;
    return r < 0 ? r : 1;
}

/* @from 0x086968
   Sends everyone the table: the entries in use, one after another. */
int CNetSession_BroadcastMemberTable(CNetSession *self)
{
    int i, len = 4;

    memset(self->sbuf, 0, 4);
    for (i = 0; i < NET_MEMBERS; i++) {
        if (!self->ent[i].present)
            continue;
        memcpy(&self->sbuf[len], &self->ent[i], sizeof self->ent[i]);
        len += (int)sizeof self->ent[i];
    }
    return CNetSession_SendRaw(self, g_broadcastMac, self->sbuf, len);
}

/* @from 0x086a60
   Sends a packet of the race with its header. */
int CNetSession_SendGamePacket(CNetSession *self, const uint8_t *to, int header, const void *data,
        int len)
{
    return CNetSession_SendPacketWithHeader(self, to, PACKET_GAME, (uint32_t)header, data, len);
}

/* @from 0x086a8c
   Sends everyone this machine's entry. */
int CNetSession_BroadcastMemberEntry(CNetSession *self)
{
    return CNetSession_SendPacket(self, g_broadcastMac, PACKET_ENTRY, &self->ent[0],
                                  (int)sizeof self->ent[0]);
}

/* @from 0x086ab8
   Sends everyone this machine's state: its colours, status and car. */
int CNetSession_BroadcastMemberState(CNetSession *self)
{
    NetStatePacket p;

    memset(&p, 0, sizeof p);
    p.colours = self->ent[0].colours;
    p.status = self->ent[0].status;
    p.car = self->ent[0].car;
    return CNetSession_SendPacket(self, g_broadcastMac, PACKET_STATE, &p, (int)sizeof p);
}

/* Whether this machine's news may go out now; otherwise they are kept for StepMemberThrottle. */
static bool MemberMayAnnounce(CNetSession *self)
{
    if (self->memberThrottle) {
        self->memberPending = 1;
        return false;
    }
    self->memberThrottle = ANNOUNCE_EVERY;
    self->memberPending = 0;
    return true;
}

/* @from 0x086afc
   Sends everyone this machine's entry, at most every 180 ticks. */
int CNetSession_AnnounceMemberEntry(CNetSession *self)
{
    return MemberMayAnnounce(self) ? CNetSession_BroadcastMemberEntry(self) : 1;
}

/* @from 0x086b40
   The same for its state. */
int CNetSession_AnnounceMemberState(CNetSession *self)
{
    return MemberMayAnnounce(self) ? CNetSession_BroadcastMemberState(self) : 1;
}

/* @from 0x086b84
   Sends everyone the session's record. */
int CNetSession_BroadcastSessionRecord(CNetSession *self)
{
    return CNetSession_SendPacket(self, g_broadcastMac, PACKET_RECORD, &self->self, (int)sizeof self->self);
}

/* @from 0x086bb0
   Sends everyone the session's status. */
int CNetSession_BroadcastSessionStatus(CNetSession *self)
{
    char p[2] = { self->self.sessionStatus, self->self.team };

    return CNetSession_SendPacket(self, g_broadcastMac, PACKET_STATUS, p, 2);
}

/* @from 0x086bec
   What the host shows of itself to those who look for one: the session's record, or nothing while it
   takes no members. */
int CNetSession_UpdateHelloData(CNetSession *self)
{
    int r;

    if (self->state != NET_HOSTING)
        return 0;
    if (self->accepting)
        r = os_match_set_hello(self->matching, (int)sizeof self->self, &self->self);
    else
        r = os_match_set_hello(self->matching, 0, NULL);
    return r < 0 ? r : 1;
}

/* @from 0x086c50
   Shows and sends the session's record, at most every 180 ticks. */
int CNetSession_AnnounceSessionRecord(CNetSession *self)
{
    CNetSession_UpdateHelloData(self);
    if (self->recordThrottle == 0) {
        self->recordThrottle = ANNOUNCE_EVERY;
        self->recordPending = 0;
        return CNetSession_BroadcastSessionRecord(self);
    }
    self->recordPending = 1;
    self->broadcastTimer = TABLE_EVERY;
    return 1;
}

/* @from 0x086cb4
   Shows the record and sends the session's status, at most every 180 ticks. */
int CNetSession_AnnounceSessionStatus(CNetSession *self)
{
    CNetSession_UpdateHelloData(self);
    if (self->recordThrottle) {
        self->recordPending = 1;
        return 1;
    }
    self->recordThrottle = ANNOUNCE_EVERY;
    self->recordPending = 0;
    return CNetSession_BroadcastSessionStatus(self);
}

/* @from 0x086d0c
   A client takes the table from its host: a whole number of entries, at most 8. It takes its own
   number from it, and sends its own entry again when the host has another. */
void CNetSession_ReceiveMemberTable(CNetSession *self, uint8_t *from, char *data, uint32_t len)
{
    uint32_t n = len / sizeof(NetEntry);
    NetEntry e, *place;
    uint32_t i;

    if (self->mode == MODE_HOST || !self->self.hostFlag || !SameMac(from, self->self.mac))
        return;
    if (len % sizeof(NetEntry) != 0 || n > NET_MEMBERS)
        return;
    for (i = 1; i < NET_MEMBERS; i++)
        self->ent[i].present = 0;
    for (i = 0; i < n; i++) {
        memcpy(&e, data + i * sizeof e, sizeof e);
        if (SameMac(self->ent[0].mac, e.mac)) {
            self->ent[0].number = e.number;
            if (memcmp(&self->ent[0], &e, sizeof e) != 0)
                CNetSession_BroadcastMemberEntry(self);
        } else {
            place = CNetSession_FindFreeMember(self);
            if (place)
                *place = e;
        }
    }
}

/* @from 0x086e8c
   Takes a player's own entry into the table. */
void CNetSession_ReceiveMemberEntry(CNetSession *self, uint8_t *from, char *data, int len)
{
    NetEntry *e;

    if (len != (int)sizeof *e)
        return;
    e = CNetSession_FindMemberByMac(self, from, 0);
    if (e)
        memcpy(e, data, sizeof *e);
}

/* @from 0x086fa8
   Takes a player's state into the table. */
void CNetSession_ReceiveMemberState(CNetSession *self, uint8_t *from, char *data, int len)
{
    NetStatePacket p;
    NetEntry *e;

    if (len != (int)sizeof p)
        return;
    memcpy(&p, data, sizeof p);
    e = CNetSession_FindMemberByMac(self, from, 0);
    if (e) {
        e->status = p.status;
        e->car = p.car;
        e->colours = p.colours;
    }
}

/* @from 0x08704c
   Takes the session's record. */
void CNetSession_ReceiveSessionRecord(CNetSession *self, uint8_t *from, char *data, int len)
{
    (void)from;
    if (len == (int)sizeof self->self)
        memcpy(&self->self, data, sizeof self->self);
}

/* @from 0x0870e8
   Takes the session's status. */
void CNetSession_ReceiveSessionStatus(CNetSession *self, uint8_t *from, char *data, int len)
{
    (void)from;
    if (len == 2) {
        self->self.sessionStatus = data[0];
        self->self.team = data[1];
    }
}

/* @from 0x087130
   Receives one packet and hands it on by its type; those of machines that are neither players nor
   the host are thrown away. Returns 0 when there was none. */
int CNetSession_ReceiveAndDispatch(CNetSession *self)
{
    uint8_t from[8] = { 0 };
    uint16_t port = 0;
    int len = (int)sizeof self->rbuf;
    char *data = (char *)self->rbuf + 4;
    int r, header;

    r = CNetSession_ReceiveRaw(self, from, &port, self->rbuf, &len);
    if (r <= 0)
        return r;
    if (!CNetSession_FindMemberByMac(self, from, 1) && !SameMac(self->self.mac, from))
        return 1;
    len -= 4;
    if (len < 0)
        return 1;
    header = self->rbuf[1] << 16 | self->rbuf[2] << 8 | self->rbuf[3];
    switch (self->rbuf[0]) {
    case PACKET_TABLE:
        CNetSession_ReceiveMemberTable(self, from, data, (uint32_t)len);
        break;
    case PACKET_RECORD:
        CNetSession_ReceiveSessionRecord(self, from, data, len);
        break;
    case PACKET_ENTRY:
        CNetSession_ReceiveMemberEntry(self, from, data, len);
        break;
    case PACKET_STATUS:
        CNetSession_ReceiveSessionStatus(self, from, data, len);
        break;
    case PACKET_STATE:
        CNetSession_ReceiveMemberState(self, from, data, len);
        break;
    case PACKET_GAME:
        GamePacketProc_Receive(&g_gamePacketProc, from, header, data, len);
        break;
    }
    return 1;
}

/* ---- starting and ending ---- */

/* @from 0x087318
   Starts a session as host (0) or client (1) with its record and this player's entry: brings the
   network up, or goes on at once when it is. */
int CNetSession_Start(CNetSession *self, int m, NetRecord *r, NetEntry *e)
{
    NetRecord record = *r;
    NetEntry entry = *e;

    CNetSession_Clear(self);
    self->mode = m;
    self->self = record;
    self->self.memberCount = 1;
    self->ent[0] = entry;
    self->ent[0].present = 1;
    self->ent[0].time = -1;
    self->ent[0].gap = -1;
    self->ent[0].distance = 0;
    if (Linked())
        return CNetSession_StartMatching(self);
    self->state = NET_LINKING;
    CAdhocControl_BringUp(&g_adhocControl);
    return 1;
}

/* @from 0x08748c
   Opens the socket and starts the matching. The host then waits for players, a client looks for
   hosts. A failure ends the session. */
int CNetSession_StartMatching(CNetSession *self)
{
    int r;

    self->accepting = 1;
    if (self->running)
        return 0;
    CNetSession_ForgetHostsSeen(self);
    CNetSession_ClearJoinRequests(self);
    CNetSession_ClearOtherMembers(self);
    self->broadcastTimer = 0;
    os_net_local_id(self->ent[0].mac);
    r = CNetSession_OpenSocket(self);
    if (r < 0)
        goto fail;
    self->matchingInited = 1;
    if (self->mode == MODE_HOST) {
        self->self.hostFlag = 1;
        self->ent[0].number = 0;
        os_net_local_id(self->self.mac);
    } else {
        self->self.hostFlag = 0;
    }
    r = os_match_create(self->mode == MODE_HOST ? OS_MATCH_HOST : OS_MATCH_CLIENT, NET_MEMBERS, 1000000,
                        5000000, 6, 500000, MatchingEventHandler);
    if (r < 0)
        goto fail;
    self->matching = r;
    r = os_match_start(self->matching, (int)sizeof self->self, &self->self);
    if (r < 0)
        goto fail;
    self->running = 1;
    if (self->mode == MODE_HOST) {
        self->ent[0].status = 1;
        self->state = NET_HOSTING;
    } else {
        self->state = NET_LOOKING;
    }
    return 1;

fail:
    CNetSession_End(self);
    self->state = NET_FAILED;
    return r;
}

/* @from 0x087648
   Stops the matching. */
int CNetSession_StopMatching(CNetSession *self)
{
    int r;

    if (!self->running)
        return 1;
    self->running = 0;
    r = os_match_stop(self->matching);
    return r < 0 ? r : 1;
}

/* ---- a tick of the session ---- */

/* @from 0x087688
   The time since the last call. */
void CNetSession_MeasureFrameTime(CNetSession *self)
{
    uint32_t t = os_time_low();

    if (self->last)
        self->dt = (int32_t)(t - self->last);
    self->last = t;
}

/* @from 0x0876c4
   The host's wait between two announcements: sends the record that was held back. */
void CNetSession_StepRecordThrottle(CNetSession *self)
{
    if (self->mode != MODE_HOST)
        return;
    if (self->recordThrottle > 0 && --self->recordThrottle == 0 && self->recordPending) {
        self->recordThrottle = ANNOUNCE_EVERY;
        self->recordPending = 0;
        CNetSession_BroadcastSessionRecord(self);
    }
}

/* @from 0x087718
   The same for this machine's entry. */
void CNetSession_StepMemberThrottle(CNetSession *self)
{
    if (self->memberThrottle > 0 && --self->memberThrottle == 0 && self->memberPending) {
        self->memberThrottle = ANNOUNCE_EVERY;
        self->memberPending = 0;
        CNetSession_BroadcastMemberEntry(self);
    }
}

/* @from 0x087760
   Ends the session when its status says that it is over. */
int CNetSession_EndIfClosed(CNetSession *self)
{
    if (self->self.sessionStatus != 9)
        return 0;
    CNetSession_End(self);
    return 1;
}

/* @from 0x0877a8
   A client's watch: while the matching lists the host and this machine, their timers start again;
   when one of them is not listed for its time, the session is over. */
int CNetSession_WatchHost(CNetSession *self, bool quick)
{
    OsNetId listed[LISTED];
    int n;

    if (!self->running)
        return 0;
    n = CNetSession_GetMatchingMembers(self, listed);
    if (n < 0)
        return n;
    if (MemberListHasMac(listed, n, self->self.mac)) {
        self->hostTimer = SILENT_SHORT;
    } else if ((self->hostTimer -= self->dt) < 0) {
        CNetSession_End(self);
        self->hostTimer = SILENT_LONG;
        self->state = NET_OVER;
        return 1;
    }
    if (MemberListHasMac(listed, n, self->ent[0].mac)) {
        self->timer[0] = quick ? SILENT_SHORT : SILENT_LONG;
    } else if ((self->timer[0] -= self->dt) < 0) {
        CNetSession_End(self);
        self->timer[0] = SILENT_LONG;
        self->state = NET_OVER;
    }
    return 1;
}

/* @from 0x0878b4
   The host's answer to one request a tick: accepted while there is room, else refused. The session
   closes when the table is full and opens again when there is room. */
int CNetSession_HandleJoinRequests(CNetSession *self)
{
    int i;

    for (i = 0; i < RR_COUNT(self->req); i++) {
        if (!self->req[i].present)
            continue;
        if (self->running && self->accepting && CNetSession_FindFreeMember(self)) {
            CNetSession_AcceptJoinRequest(self, &self->req[i]);
            CNetSession_NumberMembers(self);
            CNetSession_UpdateHelloData(self);
            self->broadcastTimer = 0;
        } else {
            CNetSession_RefuseJoinRequest(self, &self->req[i]);
        }
        return 1;
    }
    if (self->accepting && CNetSession_CountMembers(self) >= NET_MEMBERS)
        CNetSession_StopTakingMembers(self, false);
    if (!self->accepting && !self->closedByHost && CNetSession_CountMembers(self) < NET_MEMBERS)
        CNetSession_ResumeTakingMembers(self);
    return 1;
}

/* @from 0x0879d8
   The host's watch: a player the matching no longer lists for its time goes out of the table. */
int CNetSession_WatchMembers(CNetSession *self)
{
    OsNetId listed[LISTED];
    int i, n;

    if (!self->running)
        return 0;
    n = CNetSession_GetMatchingMembers(self, listed);
    if (n < 0)
        return n;
    for (i = 1; i < NET_MEMBERS; i++) {
        if (!self->ent[i].present)
            continue;
        if (MemberListHasMac(listed, n, self->ent[i].mac)) {
            self->timer[i] = SILENT_SHORT;
        } else if ((self->timer[i] -= self->dt) < 0) {
            self->timer[i] = SILENT_LONG;
            self->ent[i].present = 0;
            CNetSession_NumberMembers(self);
            self->broadcastTimer = 0;
        }
    }
    return 1;
}

/* Whether the matching runs over a connected network. */
static bool Matching(CNetSession *self)
{
    return self->state >= NET_LOOKING && self->state < NET_OVER && Linked();
}

/* @from 0x087ac4
   The host takes no more members and no longer shows itself. v: it was the host's own wish, so room
   in the table does not open it again. */
int CNetSession_StopTakingMembers(CNetSession *self, bool v)
{
    int r;

    if (self->mode != MODE_HOST)
        return 0;
    self->closedByHost = v;
    self->accepting = 0;
    if (!Matching(self))
        return 0;
    r = os_match_set_hello(self->matching, 0, NULL);
    if (r < 0)
        return r;
    self->self.sessionStatus = 2;
    return CNetSession_BroadcastSessionRecord(self);
}

/* @from 0x087b68
   The host takes members again. */
int CNetSession_ResumeTakingMembers(CNetSession *self)
{
    self->accepting = 1;
    self->closedByHost = 0;
    if (!Matching(self))
        return 0;
    CNetSession_UpdateHelloData(self);
    self->self.sessionStatus = 0;
    return CNetSession_BroadcastSessionRecord(self);
}

/* @from 0x087bf4
   A client that was accepted: once its table has as many players as the session's record says and
   the matching lists as many, it says that it has the table and has joined. */
int CNetSession_JoinedClientFrame(CNetSession *self)
{
    OsNetId listed[LISTED];
    int n;

    CNetSession_StepMemberThrottle(self);
    CNetSession_WatchHost(self, false);
    if (CNetSession_EndIfClosed(self))
        return 1;
    if (!self->self.hostFlag)
        return 0;
    if (CNetSession_CountMembers(self) != self->self.memberCount)
        return 0;
    n = CNetSession_GetMatchingMembers(self, listed);
    if (n < 0)
        return 0;
    if (self->self.memberCount != (n > 0 ? n : 1))      /* an empty list counts as one */
        return 0;
    self->ent[0].status = 1;
    CNetSession_AnnounceMemberState(self);
    self->state = NET_JOINED;
    return 0;
}

/* @from 0x087cb4
   Leaves the session. */
int CNetSession_Leave(CNetSession *self)
{
    if (Linked()) {
        CNetSession_End(self);
        self->state = NET_OVER;
    }
    return 1;
}

/* @from 0x087d0c
   Waits for the network. After the scan a host needs the group to be free and a client needs it to
   be there; once connected the matching starts. */
int CNetSession_WaitForAdhoc(CNetSession *self)
{
    switch (CAdhocControl_GetState(&g_adhocControl)) {
    case ADHOC_SCANNED:
        if (self->mode == MODE_HOST) {
            if (CAdhocControl_GetScanCount(&g_adhocControl) > 0)
                self->state = NET_GROUP_TAKEN;
            else
                CAdhocControl_JoinGroup(&g_adhocControl);
        } else if (self->mode == MODE_CLIENT) {
            if (CAdhocControl_GetScanCount(&g_adhocControl) > 0)
                CAdhocControl_JoinGroup(&g_adhocControl);
            else
                self->state = NET_NO_GROUP;
        }
        return 1;
    case ADHOC_SCANNING:
    case ADHOC_CONNECTING:
        return 1;
    case ADHOC_CONNECTED:
        return CNetSession_StartMatching(self);
    case ADHOC_DOWN:
    case ADHOC_INITIALISED:
        break;
    default:
        CNetSession_End(self);
        break;
    }
    self->state = NET_FAILED;
    return 1;
}

/* @from 0x087e08
   A client in the session. */
int CNetSession_ClientFrame(CNetSession *self)
{
    CNetSession_StepMemberThrottle(self);
    CNetSession_WatchHost(self, true);
    CNetSession_EndIfClosed(self);
    return 1;
}

/* @from 0x087e44
   The host: what was held back, the requests, the watch, and every 5 seconds the record and the
   table for everyone. */
int CNetSession_HostFrame(CNetSession *self)
{
    CNetSession_StepRecordThrottle(self);
    CNetSession_StepMemberThrottle(self);
    CNetSession_HandleJoinRequests(self);
    CNetSession_WatchMembers(self);
    if ((self->broadcastTimer -= self->dt) < 0) {
        if (CNetSession_CountMembers(self) >= 2) {
            CNetSession_BroadcastSessionRecord(self);
            CNetSession_BroadcastMemberTable(self);
        }
        CNetSession_UpdateHelloData(self);
        self->broadcastTimer = TABLE_EVERY;
    }
    CNetSession_EndIfClosed(self);
    return 1;
}

/* @from 0x087ee8
   Waits for the host's answer, and gives up after its time. */
int CNetSession_WaitForJoinAnswer(CNetSession *self)
{
    if ((self->hostTimer -= self->dt) < 0) {
        self->state = NET_REFUSED;
        self->hostTimer = 0;
    }
    return 1;
}

/* @from 0x087f34
   Once a tick: follows the network, ending the session when it fails, takes every packet that has
   come, then does the state's step. */
int CNetSession_NetSessionFrame(CNetSession *self)
{
    int link;

    CAdhocControl_Update(&g_adhocControl);
    link = CAdhocControl_GetState(&g_adhocControl);
    switch (self->state) {
    case NET_OVER:
        return CNetSession_Leave(self);
    case NET_FAILED:
        if (link == ADHOC_FAILED || link == ADHOC_ERROR)
            CNetSession_End(self);
        return 1;
    case NET_NONE:
    case NET_GROUP_TAKEN:
    case NET_NO_GROUP:
        return 1;
    }
    CNetSession_MeasureFrameTime(self);
    if (link == ADHOC_FAILED) {
        CNetSession_End(self);
        return 1;
    }
    if (link != ADHOC_SCANNING && link != ADHOC_SCANNED && link != ADHOC_CONNECTING
        && link != ADHOC_CONNECTED) {
        CNetSession_End(self);
        self->state = NET_FAILED;
        return 1;
    }
    while (CNetSession_ReceiveAndDispatch(self) > 0)
        ;
    switch (self->state) {
    case NET_LINKING:
        return CNetSession_WaitForAdhoc(self);
    case NET_ASKING:
        return CNetSession_WaitForJoinAnswer(self);
    case NET_ACCEPTED:
        return CNetSession_JoinedClientFrame(self);
    case NET_JOINED:
        return CNetSession_ClientFrame(self);
    case NET_HOSTING:
        return CNetSession_HostFrame(self);
    }
    return 1;
}

/* @from 0x088138
   Ends the session: closes the socket, stops the matching, empties the table and takes the network
   down. */
void CNetSession_End(CNetSession *self)
{
    CNetSession_CloseSocket(self);
    CNetSession_StopMatching(self);
    if (self->matching >= 0) {
        os_match_delete(self->matching);
        self->matching = -1;
    }
    self->matchingInited = 0;
    self->state = NET_NONE;
    self->self.memberCount = 1;
    self->mode = MODE_HOST;
    CNetSession_ClearOtherMembers(self);
    CAdhocControl_ShutDown(&g_adhocControl);
}

/* @from 0x0881ec
   Ends the session as a failed one. */
void CNetSession_EndWithFailure(CNetSession *self)
{
    CNetSession_End(self);
    self->state = NET_FAILED;
}
