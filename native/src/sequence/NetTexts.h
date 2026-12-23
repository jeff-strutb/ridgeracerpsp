/* NetTexts.h: the texts of the network battle's screens. Names of cars, courses and classes and what the original has said
 * already come from the game's own messages; the rest is here, in its five languages. */
#ifndef SEQUENCE_NETTEXTS_H
#define SEQUENCE_NETTEXTS_H

typedef enum NetText {
    NT_LOBBY, NT_READY, NT_NOT_READY, NT_START, NT_LEAVE, NT_LEAVE_GAME, NT_QUIT_RACE, NT_HOST, NT_JOINING, NT_OPEN_PLACE, NT_TIME_UP,
    NT_LEFT, NT_NOW_RACING, NT_FULL_NOW, NT_PLAYERS,
    /* the line at the foot */
    NT_HELP_HOST, NT_HELP_SEARCH, NT_HELP_BACK, NT_HELP_ENTER, NT_HELP_RACING, NT_HELP_FULL, NT_HELP_VERSION,
    NT_HELP_ALONE, NT_HELP_NOT_READY, NT_HELP_START, NT_HELP_READY, NT_HELP_READY_HOST, NT_HELP_IS_READY,
    NT_HELP_MACHINE, NT_HELP_COURSE, NT_HELP_CLASS, NT_HELP_HANDICAP, NT_HELP_LEAVE, NT_HELP_PICK, NT_HELP_COLOUR, NT_HELP_GEARS, NT_HELP_LOBBY,
    NT_HELP_HOST_NEAR, NT_HELP_SEARCH_NEAR,     /* for the first two, on a phone: it has Bluetooth as well */
    /* why it is over */
    NT_NO_NETWORK, NT_HOST_LEFT, NT_LOST, NT_FULL, NT_RACING, NT_VERSION,
    NT_WAITING,
    NET_TEXTS
} NetText;

const char *NetTexts_Get(NetText text);         /* in the player's language, UTF-8 */
/* A message of the game's as UTF-8, its lines apart by \n; valid until dozens more have been asked for. */
const char *NetTexts_Message(int id);

#endif
