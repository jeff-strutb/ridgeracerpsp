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
   replaced by the key or the controller's button assigned to it. s itself when it names none.
   What it says of the wireless battle it says of the network battle, which has its place.
   On a touch screen it says to tap and to swipe where the disc's says to press, and names no button. */
const int16_t *PromptText(const CMessageText *m, const int16_t *s, PromptRoom *room);

/* What the texts since the last call named: OS_PAD_* for START, SELECT, L, R and the four signs, and with fingers
   PROMPT_TAP when the text itself is to be tapped for it. */
enum { PROMPT_TAP = 0x10 };
int PromptTextNamed(void);
/* A text that was drawn from x0, y0 to x1, y1 named these. Each tick it is drawn. */
void PromptTextDrawn(int named, float x0, float y0, float x1, float y1);
/* The message is nothing but a button's sign, and fingers are in use: nothing is to be drawn for it. */
int PromptTextIsSign(int id);

#endif
