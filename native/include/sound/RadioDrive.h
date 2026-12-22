/* RadioDrive.h: what the DJ knows of the course (src/sound/RadioDrive.cpp): its corners with their
   times, and which jumps, corners and drifts he talks about. */
#ifndef RR_SOUND_RADIODRIVE_H
#define RR_SOUND_RADIODRIVE_H

#include "rr/rr_types.h"
#include "sound/SoundFiles.h"

typedef struct RadioDrive {
    const DiscDrive *bin;
    int32_t courseIndex;        /* -1: none */
    const char *courseRow;      /* the course's row in the course table */
    float lastCornerPos;        /* metres along the course */
    float lastStraightPos;
    int32_t talkJump[4];
    int32_t jumpLarge[4];
    int32_t talkCorner[3];
    int32_t talkDrift[3];
} RadioDrive;
RR_SIZE32(RadioDrive, 76);
RR_OFF32(RadioDrive, talkCorner, 52);

void RadioDrive_Init(RadioDrive *self);
void RadioDrive_Fini(RadioDrive *self);
int RadioDrive_Attach(RadioDrive *self, const void *data);
void RadioDrive_Update(RadioDrive *self);
int RadioDrive_SelectCourse(RadioDrive *self, const char *course);
void RadioDrive_ClearSelection(RadioDrive *self);
int RadioDrive_GetPointCount(RadioDrive *self);
int RadioDrive_GetCornerStart(RadioDrive *self, int point, int cls);
int RadioDrive_GetCornerEnd(RadioDrive *self, int point, int cls);
int RadioDrive_GetCornerLimitTime(RadioDrive *self, int point, int cls);
int RadioDrive_GetCornerValue4(RadioDrive *self, int point, int cls);
float RadioDrive_GetLastCornerPos(RadioDrive *self);
float RadioDrive_GetLastStraightPos(RadioDrive *self);
int RadioDrive_TalksAboutJump(RadioDrive *self, int i);
int RadioDrive_IsLargeJump(RadioDrive *self, int i);
int RadioDrive_TalksAboutCorner(RadioDrive *self, int i);
int RadioDrive_TalksAboutDrift(RadioDrive *self, int i);
const DiscDriveCourse *RadioDrive_GetCourseSub(RadioDrive *self, int course);
int RadioDrive_GetCornerTableOffset(RadioDrive *self, int course);
const char *RadioDrive_GetCourseName(RadioDrive *self, int course);
const DiscDriveCorner *RadioDrive_GetCornerEntry(RadioDrive *self, int course, int point, int cls);
int RadioDrive_GetCoursePointCount(RadioDrive *self, int course);
int RadioDrive_GetCourseCornerStart(RadioDrive *self, int course, int point, int cls);
int RadioDrive_GetCourseCornerEnd(RadioDrive *self, int course, int point, int cls);
int RadioDrive_GetCourseCornerLimitTime(RadioDrive *self, int course, int point, int cls);
int RadioDrive_GetCourseCornerValue4(RadioDrive *self, int course, int point, int cls);
int RadioDrive_ClassToColumn(RadioDrive *self, int cls);
void RadioDrive_ClearCourseValues(RadioDrive *self);

#endif
