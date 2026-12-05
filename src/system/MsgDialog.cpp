/* The message dialog object file (retail 0x099718 to 0x099948): opens the system message
   dialog for an error code or for one of the game's messages (in the current language),
   and steps it until it has closed. */

#include <string.h>

int GetLanguage();
void WaitGraphics();

extern "C" {
typedef struct SceUtilityMsgDialogParams {
    unsigned int size;
    int language;
    int buttonSwap;
    int graphicsThread;
    int accessThread;
    int fontThread;
    int soundThread;
    int result;
    int reserved[4];
    int unknown;
    int mode;
    unsigned int errorValue;
    char message[512];
} SceUtilityMsgDialogParams;

int sceUtilityMsgDialogInitStart(SceUtilityMsgDialogParams *params);
int sceUtilityMsgDialogGetStatus(void);
int sceUtilityMsgDialogUpdate(int n);
int sceUtilityMsgDialogShutdownStart(void);
}

/* The game's dialog messages, seven languages per message. */
extern const char *g_dialogMessages[][7];

/* @implements 0x099718 us _Z15OpenErrorDialogP25SceUtilityMsgDialogParamsi
   WHAT IT DOES: Opens the message dialog for a system error code. */
void OpenErrorDialog(SceUtilityMsgDialogParams *p, int error)
{
    memset(p, 0, sizeof *p);
    p->size = sizeof *p;
    int lang = GetLanguage();
    if (lang == 6)
        lang = 1;
    p->language = lang;
    p->buttonSwap = 1;
    p->graphicsThread = 17;
    p->accessThread = 19;
    p->fontThread = 18;
    p->soundThread = 16;
    p->mode = 0;
    p->errorValue = error;
    sceUtilityMsgDialogInitStart(p);
}

/* @implements 0x0997ac us _Z17OpenMessageDialogP25SceUtilityMsgDialogParamsi
   WHAT IT DOES: Opens the message dialog with one of the game's messages in the current
   language. */
void OpenMessageDialog(SceUtilityMsgDialogParams *p, int msg)
{
    memset(p, 0, sizeof *p);
    p->size = sizeof *p;
    int lang = GetLanguage();
    if (lang == 6)
        lang = 1;
    p->language = lang;
    p->buttonSwap = 1;
    p->graphicsThread = 17;
    p->accessThread = 19;
    p->fontThread = 18;
    p->soundThread = 16;
    p->mode = 1;
    memcpy(p->message, g_dialogMessages[msg][GetLanguage()], sizeof p->message);
    sceUtilityMsgDialogInitStart(p);
}

/* @implements 0x0998d0 us _Z10StepDialogP25SceUtilityMsgDialogParams
   WHAT IT DOES: Steps the open dialog: updates it while visible, starts its shutdown when
   the player has answered; returns 1 once it has closed, else the step's result. */
int StepDialog(SceUtilityMsgDialogParams *p)
{
    int r = 0;
    WaitGraphics();
    switch (sceUtilityMsgDialogGetStatus()) {
    case 2:
        r = sceUtilityMsgDialogUpdate(1);
        break;
    case 1:
    case 4:
        break;
    case 0:
        r = 1;
        break;
    case 3:
        r = sceUtilityMsgDialogShutdownStart();
        break;
    }
    return r;
}
