/* MsgDialog.h: the dialog that shows an error or one of the game's messages until it is closed. */
#ifndef SYSTEM_MSGDIALOG_H
#define SYSTEM_MSGDIALOG_H

#include "rr/rr_os.h"                   /* OsMsgRequest: the dialog itself */
#include "rr/rr_types.h"

typedef OsMsgRequest MsgDialogParams;
extern MsgDialogParams g_msgDialog;     /* the one the mode jobs show; defined in MsgDialog.c */

enum { DIALOG_MESSAGES = 3 };
extern const char *const g_dialogMessages[DIALOG_MESSAGES][7] RR_DATA(0x1d49f4);        /* by language */

void OpenErrorDialog(MsgDialogParams *p, int error);
void OpenMessageDialog(MsgDialogParams *p, int msg);
int  StepDialog(MsgDialogParams *p);    /* 1 once it has closed */

#endif
