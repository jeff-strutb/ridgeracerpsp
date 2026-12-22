/* main.h: the start of the program. (main.cpp.)
 *
 * rr_main itself is declared in rr/rr_os.h: platform/ calls it. The console's callbacks (ExitCallback,
 * PowerCallback) and modules (LoadModule, LoadSystemModules) have no native form: closing the window
 * ends the main loop. */
#ifndef SYSTEM_MAIN_H
#define SYSTEM_MAIN_H

#include "rr/rr_types.h"

void SetDataDir(const char *dir);       /* into g_dataDir (system/FileIo.h) */

#endif
