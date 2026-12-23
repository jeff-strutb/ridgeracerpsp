/* NetSession.h: a game with other machines on the local network or nearby: finding one, the lobby, and the race's
 * controls. It knows nothing of cars or of drawing.
 *
 * One machine is the host. It announces its game, says who is in it and what is raced, and has the last word on
 * every player's controls. The others talk to the host only. Nothing is ever sent as "this has happened", which
 * could be lost: each side repeats what is so now, the host the whole lobby and a guest its own part of it, until
 * the other side is seen to know it.
 *
 * In a race only the controls travel. Every machine drives all the cars itself, by the same steps
 * (race/NetSim.h), and guesses the controls that have not arrived yet: a wrong guess is taken back and driven
 * again. The controls count by the race's ticks from 0 on. A packet has all that the other side does not have yet, so
 * a lost one costs nothing but its time.
 */
#ifndef NET_NETSESSION_H
#define NET_NETSESSION_H

#include "rr/rr_os.h"
#include "rr/rr_types.h"

enum { NET_PLAYERS = 4, NET_NAME = 16, NET_GAMES = 8 };

/* NetSession.state */
enum {
    NET_OFF,
    NET_SEARCHING,              /* looks for games: found[] */
    NET_JOINING,                /* has asked for a place */
    NET_IN_GAME                 /* host or guest, in the lobby or the race */
};

/* NetSession.ended: why it is back at NET_OFF or NET_SEARCHING without having asked */
enum {
    NET_END_NONE,
    NET_END_NO_NETWORK,
    NET_END_HOST_LEFT,
    NET_END_LOST,               /* nothing was heard of the host for five seconds */
    NET_END_FULL,
    NET_END_RACING,             /* the game that was asked has a race on */
    NET_END_VERSION             /* the other machine has another version of the game or of its data */
};

/* NetLobby.phase */
enum { NET_PHASE_LOBBY, NET_PHASE_LOADING, NET_PHASE_RACE };

typedef struct NetPlayer {
    uint8_t present;
    uint8_t car;                /* the menus' number, from 1 */
    uint8_t colour;             /* 0 the car's own, else the menus' number */
    uint8_t manual;             /* changes gears by hand */
    uint8_t ready;
    uint8_t loaded;             /* the number of the race it has loaded */
    uint8_t done;               /* and of the race it has seen the end of */
    uint8_t delay;              /* ticks between its controls and what they do, from the way they have to go */
    uint16_t ping;              /* there and back, in milliseconds */
    char name[NET_NAME];
} NetPlayer;

typedef struct NetLobby {
    uint8_t phase;
    uint8_t race;               /* a number for each race, never 0 */
    uint8_t course;             /* the menus' number, from 1 */
    uint8_t carClass;           /* the class that may be driven: 1 to 7 */
    uint8_t catchUp;            /* how much faster the cars behind are, 0 none to 3 */
    uint8_t racers;             /* a bit for each player the race began with. One who leaves is not present any more,
                                   but the name and the car stay until the lobby */
    uint32_t seed;              /* the race's random numbers start here */
    NetPlayer player[NET_PLAYERS];      /* 0 is the host */
} NetLobby;

/* A game that was found. */
typedef struct NetGame {
    uint32_t session;
    OsNetAddr at;
    double heard;               /* os_net_ms */
    double heardThere;          /* the same, from the address in at */
    uint8_t players, course, carClass, racing;
    uint8_t same;               /* its version is this one's */
    char host[NET_NAME];
} NetGame;

typedef struct NetSession {
    int state;
    int ended;
    int host;                   /* 1: this machine is */
    int me;                     /* this machine's player */
    uint32_t session;
    NetLobby lobby;
    NetGame found[NET_GAMES];
    int games;
} NetSession;
extern NetSession g_net;

/* What the cars of a class are is not this module's business: gives the car itself when it is of the class, else
   one that is. Set before anything else. dataId: differs when the game's data does. */
void NetSession_Setup(int (*fitCar)(int car, int carClass), uint32_t dataId);

/* ---- finding a game ---- */
/* own: name, car, colour, manual. */
int  NetSession_Host(const NetPlayer *own, int course, int carClass);  /* 0, or -1: no network */
int  NetSession_Search(const NetPlayer *own);
void NetSession_Join(const NetGame *game);
/* Out of the game, or of the search, and the others hear of it. Also at the program's end. */
void NetSession_Leave(void);
/* Receives, answers and sends: once a tick, whatever the game does, and while it loads. */
void NetSession_Step(void);

/* ---- the lobby ---- */
static inline NetPlayer *NetSession_Me(void) { return &g_net.lobby.player[g_net.me]; }
int  NetSession_Players(void);
int  NetSession_IsRacer(int player);
void NetSession_SetCar(int car, int colour, int manual);    /* takes back that the player is ready */
void NetSession_SetReady(int ready);
/* The host's: what is raced. A player whose car is not of the class gets another. */
void NetSession_SetRace(int course, int carClass, int catchUp);
int  NetSession_CanStart(void);         /* two or more, and all of them ready, the host too */
void NetSession_Start(uint32_t seed);
void NetSession_SetLoaded(void);        /* this machine is ready for the race's first tick */
void NetSession_SetDone(void);          /* and has seen its end */
/* The host's: the race ends here and now for everybody, without a result, and the lobby is open again. */
void NetSession_CallOff(void);
int  NetSession_CalledOff(void);        /* the last race was ended like that */

/* ---- the race's controls ---- */
/* A player's controls in a tick are DriveBits.word (race/RidgeCarBase.h), 17 bits, and this one: from this tick on
   the player is gone. */
enum { NET_GONE = 1 << 17, NET_INPUT = (1 << 18) - 1 };
/* In a guess: pressing for another gear or for the nitro is not guessed to go on. */
enum { NET_PRESSES = 1 << 14 | 1 << 15 | 1 << 16 };
enum { NET_INPUTS = 1024 };             /* ticks that are remembered */

/* The controls of this machine's player for the race's ticks up to tick: those that have none yet get input. The
   first of them gets its presses, the rest what is held. */
void NetInput_Put(int tick, uint32_t input);
/* The best that is known of a player's controls in a tick. */
uint32_t NetInput_Get(int player, int tick);
/* Every player's controls are certain up to here, not including it. */
int  NetInput_Certain(void);
/* Where the race should be now: the host's tick, as far as a guest can tell. Below 0: it has not begun. */
double NetRace_Now(void);
/* The host's race has done its ticks up to here. */
void NetRace_SetTick(int tick);
/* The controls of this tick are in: they go out now and not with the next NetSession_Step. */
void NetRace_Send(void);

/* ---- the same race everywhere ---- */
/* Every machine says how its cars stand at some certain ticks, as a number. The host's is right. */
void NetRace_SetHash(int tick, uint32_t hash);
/* The host's number for the tick. Returns whether it is known. */
int  NetRace_HostHash(int tick, uint32_t *hash);
/* A guest whose cars stand elsewhere asks for the host's; the host is asked for them, and gives them. */
void NetRace_AskState(void);
int  NetRace_StateAsked(void);
void NetRace_GiveState(int tick, const void *state, int size);
/* They have come: their tick, and state holds them until the next call; else -1. */
int  NetRace_TakeState(const void **state, int *size);

#endif
