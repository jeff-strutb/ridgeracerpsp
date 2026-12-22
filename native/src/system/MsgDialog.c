/* The system's message dialog: an error of the system, or one of the game's messages in its
   language. */
#include <stdio.h>
#include <string.h>
#include "system/Graphics.h"
#include "system/Language.h"
#include "system/MsgDialog.h"

MsgDialogParams g_msgDialog;

static void Prepare(MsgDialogParams *p)
{
    int language = GetLanguage();

    memset(p, 0, sizeof *p);
    p->language = language == LANG_AMERICAN ? LANG_ENGLISH : language;
}

/* @from 0x099718
   Shows the message that belongs to an error. */
void OpenErrorDialog(MsgDialogParams *p, int error)
{
    Prepare(p);
    p->mode = 0;
    p->error = (uint32_t)error;
    os_msg_begin(p);
}

/* @from 0x0997ac
   Shows one of the game's messages. */
void OpenMessageDialog(MsgDialogParams *p, int msg)
{
    Prepare(p);
    p->mode = 1;
    snprintf(p->text, sizeof p->text, "%s", g_dialogMessages[msg][GetLanguage()]);
    os_msg_begin(p);
}

/* @from 0x0998d0
   A step of the dialog; 1 once it has closed. */
int StepDialog(MsgDialogParams *p)
{
    (void)p;
    WaitGraphics();
    switch (os_msg_status()) {
    case OS_DIALOG_VISIBLE:
        return os_msg_update();
    case OS_DIALOG_FINISHED:
        return os_msg_shutdown();
    case OS_DIALOG_NONE:
        return 1;
    }
    return 0;
}
