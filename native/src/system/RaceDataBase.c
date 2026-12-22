/* The race database: the "Race" table, with the order of the races, their courses and the cars'
   settings. The main loop fills it from the DB package. */
#include "system/DataBase.h"

/* @from 0x037abc 0x037b38 0x037b58
   Constructed empty by the startup (Startup.c). */
CDataBase g_raceDataBase;
