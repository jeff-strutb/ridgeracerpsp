/* NetSession.h: CNetSession: a wireless race's session: finding hosts, joining, the table of players
 * and the packets between them.
 *
 * The network itself is os_net and os_match of rr/rr_os.h: the ids kept here are theirs. */
#ifndef SYSTEM_NETSESSION_H
#define SYSTEM_NETSESSION_H

#include "rr/rr_os.h"
#include "rr/rr_types.h"

enum { NET_MEMBERS = 8, NET_PORT = 12345 };

/* What a host tells about its session. The lobby (sequence/WirelessBattleModeJob) also calls these
   present (hostFlag), color (team) and flags (raceSettings). */
typedef struct NetRecord {
    char name[9];                       /* the host's */
    char sessionStatus;                 /* 0 open, 2 closed for now, 4 the race starts, 5 the lobby, 9 over */
    char hostFlag;                      /* the record is in use */
    char team;                          /* the host's colour in the menus */
    uint8_t mac[6];
    uint8_t raceSettings;               /* bits 0-1 the rank, 2-4 the group */
    uint8_t memberCount;                /* in the lobby's lists of racers, the car */
    uint32_t record;                    /* bits 0-23 games played, 24-31 per cent won */
    int32_t startTime;
} NetRecord;
RR_SIZE32(NetRecord, 0x1c);
RR_OFF32(NetRecord, sessionStatus, 0x9);
RR_OFF32(NetRecord, mac, 0xc);
RR_OFF32(NetRecord, record, 0x14);

/* One player. */
typedef struct NetEntry {
    char name[10];
    char status;                        /* 0 there, 1 has the table, 3 ready, 4 starts the race */
    char number;                        /* 0 the host */
    uint8_t mac[6];
    char present;                       /* the entry is in use */
    uint8_t car;
    uint32_t colours;                   /* body and lights */
    uint32_t record;                    /* as in NetRecord */
    int32_t time;                       /* the finishing time */
    int32_t gap;                        /* to the winner; -1 did not finish */
    float distance;                     /* driven */
} NetEntry;
RR_SIZE32(NetEntry, 0x28);
RR_OFF32(NetEntry, status, 0xa);
RR_OFF32(NetEntry, mac, 0xc);
RR_OFF32(NetEntry, present, 0x12);
RR_OFF32(NetEntry, colours, 0x14);
RR_OFF32(NetEntry, distance, 0x24);

static inline int  NetRecordGames(uint32_t record)      { return (int)(record & 0xffffff); }
static inline int  NetRecordWinPercent(uint32_t record) { return (int)(record >> 24); }

/* The packet of a member's state. */
typedef struct NetStatePacket {
    uint32_t colours;
    char status;
    uint8_t car;
} NetStatePacket;
RR_SIZE32(NetStatePacket, 0x8);

typedef struct CNetSession {
    int32_t state;                      /* 0 none, 2 looking for hosts, 4 .. joining, 6 joined, 8 hosting,
                                           9 over, 10 failed */
    int32_t mode;                       /* 0 the host, 1 a client */
    uint8_t matchingInited;
    uint8_t running;
    uint8_t accepting;                  /* the host takes members */
    uint8_t closedByHost;
    int32_t sema;                       /* -1: nothing to guard, all runs in one thread */
    int32_t matching;                   /* os_match_create's number, -1 none */
    int32_t pdp;                        /* os_net_open's number, -1 none */
    uint32_t last;                      /* the time of the last frame, */
    int32_t dt;                         /* and since then, in microseconds */
    int32_t hostTimer;
    int32_t broadcastTimer;
    int32_t recordThrottle, memberThrottle;     /* frames until the next announcement may go out */
    int32_t timer[NET_MEMBERS];         /* per member: how long it may still stay silent */
    uint8_t recordPending, memberPending;
    NetRecord self;                     /* the session: this host's, or the one joined */
    NetRecord pend[2];                  /* the hosts a client sees */
    NetEntry ent[NET_MEMBERS];          /* the players; 0 is this machine's */
    NetEntry req[4];                    /* who asks to join */
    uint8_t rbuf[512], sbuf[512];
} CNetSession;
RR_SIZE32(CNetSession, 0x688);
RR_OFF32(CNetSession, self, 0x54);
RR_OFF32(CNetSession, pend, 0x70);
RR_OFF32(CNetSession, ent, 0xa8);
RR_OFF32(CNetSession, req, 0x1e8);
RR_OFF32(CNetSession, rbuf, 0x288);
extern CNetSession g_netSession;
extern const uint8_t g_broadcastMac[6]; /* six times 0xff */

int  MemberListHasMac(const OsNetId *members, int n, const uint8_t *mac);
void MatchingEventHandler(int id, int event, uint8_t *mac, int optlen, void *opt);

void CNetSession_Init(CNetSession *self);
void CNetSession_Fini(CNetSession *self);
void CNetSession_Clear(CNetSession *self);
void CNetSession_SetState(CNetSession *self, int s);
void CNetSession_SetMemberStatus(CNetSession *self, char v);
void CNetSession_SetSessionStatus(CNetSession *self, char v);
char CNetSession_GetMemberStatus(CNetSession *self);
char CNetSession_GetSessionStatus(CNetSession *self);
void CNetSession_Fail(CNetSession *self);
void CNetSession_FailOnError(CNetSession *self, int error);
void CNetSession_HandleMatchingEvent(CNetSession *self, int id, int event, uint8_t *mac,
        int optlen, void *opt);
void CNetSession_HostHandleMatchingEvent(CNetSession *self, int id, int event, uint8_t *mac,
        int optlen, void *opt);
void CNetSession_ClientHandleMatchingEvent(CNetSession *self, int id, int event, uint8_t *mac,
        int optlen, void *opt);
void CNetSession_ClearOtherMembers(CNetSession *self);
NetEntry *CNetSession_FindFreeMember(CNetSession *self);
NetRecord *CNetSession_FindHostSeenByMac(CNetSession *self, const uint8_t *mac);
int CNetSession_CountMembers(CNetSession *self);
void CNetSession_NumberMembers(CNetSession *self);
NetEntry *CNetSession_FindMemberByNumber(CNetSession *self, int n);
int CNetSession_FindOtherMemberIndex(CNetSession *self, int n);
NetEntry *CNetSession_FindMemberByMac(CNetSession *self, const uint8_t *mac, uint8_t withSelf);
void CNetSession_ForgetHostsSeen(CNetSession *self);
NetRecord *CNetSession_FindHostSeenSlot(CNetSession *self, NetRecord *r);
int CNetSession_ForgetHostSeen(CNetSession *self, NetRecord *r);
int CNetSession_ForgetHostSeenByMac(CNetSession *self, const uint8_t *mac);
void CNetSession_ClearJoinRequests(CNetSession *self);
NetEntry *CNetSession_FindJoinRequestSlot(CNetSession *self, NetEntry *r);
int CNetSession_RemoveJoinRequest(CNetSession *self, NetEntry *r);
int CNetSession_RequestJoin(CNetSession *self, NetRecord *r);
int CNetSession_WithdrawJoinRequest(CNetSession *self, NetRecord *r);
int CNetSession_AcceptJoinRequest(CNetSession *self, NetEntry *r);
int CNetSession_RefuseJoinRequest(CNetSession *self, NetEntry *r);
int CNetSession_IsUp(CNetSession *self);
/* how many, at most 16, into buf; negative on an error */
int CNetSession_GetMatchingMembers(CNetSession *self, OsNetId *buf);
bool CNetSession_IsOpenToJoin(CNetSession *self);
void CNetSession_OpenLobby(CNetSession *self);
void CNetSession_StartRaceAsHost(CNetSession *self);
bool CNetSession_IsRaceStarting(CNetSession *self);
void CNetSession_AcknowledgeRaceStart(CNetSession *self);
bool CNetSession_HasJoinedHost(CNetSession *self);
int CNetSession_SetReady(CNetSession *self, bool b);
int CNetSession_AllMembersHaveStatus(CNetSession *self, int v, uint8_t withSelf);
int CNetSession_AreOthersReady(CNetSession *self);
int CNetSession_OpenSocket(CNetSession *self);
int CNetSession_SendRaw(CNetSession *self, const uint8_t *to, const void *data, int len);
int CNetSession_SendPacket(CNetSession *self, const uint8_t *to, int type, const void *data, int len);
int CNetSession_SendPacketWithHeader(CNetSession *self, const uint8_t *to, int type,
        uint32_t header, const void *data, int len);
int CNetSession_ReceiveRaw(CNetSession *self, uint8_t *from, uint16_t *port, void *buf, int *len);
int CNetSession_CloseSocket(CNetSession *self);
int CNetSession_BroadcastMemberTable(CNetSession *self);
int CNetSession_SendGamePacket(CNetSession *self, const uint8_t *to, int header, const void *data,
        int len);
int CNetSession_BroadcastMemberEntry(CNetSession *self);
int CNetSession_BroadcastMemberState(CNetSession *self);
int CNetSession_AnnounceMemberEntry(CNetSession *self);
int CNetSession_AnnounceMemberState(CNetSession *self);
int CNetSession_BroadcastSessionRecord(CNetSession *self);
int CNetSession_BroadcastSessionStatus(CNetSession *self);
int CNetSession_UpdateHelloData(CNetSession *self);
int CNetSession_AnnounceSessionRecord(CNetSession *self);
int CNetSession_AnnounceSessionStatus(CNetSession *self);
void CNetSession_ReceiveMemberTable(CNetSession *self, uint8_t *from, char *data, uint32_t len);
void CNetSession_ReceiveMemberEntry(CNetSession *self, uint8_t *from, char *data, int len);
void CNetSession_ReceiveMemberState(CNetSession *self, uint8_t *from, char *data, int len);
void CNetSession_ReceiveSessionRecord(CNetSession *self, uint8_t *from, char *data, int len);
void CNetSession_ReceiveSessionStatus(CNetSession *self, uint8_t *from, char *data, int len);
int CNetSession_ReceiveAndDispatch(CNetSession *self);
int CNetSession_Start(CNetSession *self, int m, NetRecord *r, NetEntry *e);
int CNetSession_StartMatching(CNetSession *self);
int CNetSession_StopMatching(CNetSession *self);
void CNetSession_MeasureFrameTime(CNetSession *self);
void CNetSession_StepRecordThrottle(CNetSession *self);
void CNetSession_StepMemberThrottle(CNetSession *self);
int CNetSession_EndIfClosed(CNetSession *self);
int CNetSession_WatchHost(CNetSession *self, bool quick);
int CNetSession_HandleJoinRequests(CNetSession *self);
int CNetSession_WatchMembers(CNetSession *self);
int CNetSession_StopTakingMembers(CNetSession *self, bool v);
int CNetSession_ResumeTakingMembers(CNetSession *self);
int CNetSession_JoinedClientFrame(CNetSession *self);
int CNetSession_Leave(CNetSession *self);
int CNetSession_WaitForAdhoc(CNetSession *self);
int CNetSession_ClientFrame(CNetSession *self);
int CNetSession_HostFrame(CNetSession *self);
int CNetSession_WaitForJoinAnswer(CNetSession *self);
int CNetSession_NetSessionFrame(CNetSession *self);
void CNetSession_End(CNetSession *self);
void CNetSession_EndWithFailure(CNetSession *self);

#endif
