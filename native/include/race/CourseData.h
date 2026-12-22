/* CourseData.h: the course database and the loading of a course's files (race/CourseFiles.h). */
#ifndef RACE_COURSEDATA_H
#define RACE_COURSEDATA_H

#include "rr/rr_types.h"
#include "system/DataBase.h"

typedef struct ReplayFile ReplayFile;           /* race/CamTV.h */

/* The computer cars' line, an entry per road point (ComCarLine). */
typedef struct ComCarLinePoint {
    float d;                    /* across the road */
    int16_t angle;              /* the heading, 65536 to a turn */
    int16_t unk_6;
} ComCarLinePoint;
RR_SIZE32(ComCarLinePoint, 0x8);

extern CDataBase g_courseDataBase;          /* a row per course: "IsReverse" and the like */

void ShowFreeScene(void);                   /* shows the scene of the course's textures, */
void ShowScene(void);                       /* and of its other files: both by the course's name */
void LoadFreeTextures(void);
void LoadCourse(void);
const ReplayFile *GetReplayData(void);
const ComCarLinePoint *GetComCarLine(void);

#endif
