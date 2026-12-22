/* PromptText.h: the pad's buttons in the game's texts, as what the player really presses. The port's own. */
#ifndef SYSTEM_PROMPTTEXT_H
#define SYSTEM_PROMPTTEXT_H

#include "system/MessageText.h"

/* Room for the texts of one layout that name a button. */
typedef struct PromptRoom {
    int16_t code[1024];
    int used;
} PromptRoom;

/* The message s, its first code the font, with the name of each button (START, SELECT, L, R, and the four signs)
   replaced by the key or the controller's button assigned to it. s itself when it names none. */
const int16_t *PromptText(const CMessageText *m, const int16_t *s, PromptRoom *room);

#endif
