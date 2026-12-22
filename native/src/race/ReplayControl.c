/* The cameras of a race: the opening's scenery, the two views while driving, and the replay after the
 * finish, which follows the lists of the course's Replay file. */
#include "race/ReplayControl.h"

#include "race/MapManager.h"
#include "race/Race2DBase.h"
#include "rr/rr_gfx.h"
#include "rr/rr_pack.h"
#include "sequence/SequenceManager.h"
#include "system/CustomController.h"
#include "system/MainLoopJob.h"

float g_tvClock;
int32_t g_tvLap;

/* The numbers of the cameras (ReplayCameraSet.cam). A mode's high half is a mount, counted from 1. */
enum {
    CAMERA_EYE = 0,
    CAMERA_CHASE = 1,
    CAMERA_BESIDE = 2,
    CAMERA_ON_BOARD = 3,
    CAMERA_TV = 4,
    CAMERA_SCENERY = 5,
    CAMERA_NONE = 6
};
enum { CAMERA_COUNT = 9 };

/* g_replayDisplay.flags: the first of the two driving views is chosen, on one screen or the other. */
enum { DISPLAY_VIEW_0 = 0x8000, DISPLAY_VIEW_0_OTHER = 0x10000 };

/* What the overlay shows (CRace2DBase.startLevel): during the opening 1 and up, then these. */
enum { OVERLAY_SLIDES_IN = 16, OVERLAY_SHOWN = 17 };

/* Puts the view's place and angles in its matrix. */
static void SetCamera(RaceView *v)
{
    Angle a = { v->angleY };
    Angle b = { v->angleX };
    Angle c = { v->angleZ };
    Matrix m;

    PushTransform();
    SetIdentityTransform();
    WrapAngle(&a);
    RotateY(a.a);
    WrapAngle(&b);
    RotateX(b.a);
    WrapAngle(&c);
    RotateZ(c.a);
    SetTranslation(v->base.pos.x, v->base.pos.y, v->base.pos.z);
    InvertTransform();
    StoreTransform(&m);
    PopTransform();
    CView_SetView(&v->base, &m);
}

/* @from 0x07df70
   The length of the race's Replay file. InitReplay takes the file itself. */
int FindRecordedReplay(CCamCtrl *r)
{
    const ReplayFile *info = CSequence_FindNamedData(&g_sequence, "Replay");

    (void)r;
    return info->length / 5;
}

/* @from 0x07dfcc */
int GetOpeningFrame(CCamCtrl *r)
{
    return r->openingClock / 5;
}

/* The race's Replay file, in a copy of its own: the places and distances worked out here are written into
   it, and courses with equal files share theirs. The copy stays until the next race has made its own. */
static const ReplayFile *CopyReplayFile(void)
{
    static ReplayFile *copy;
    ReplayFile *file = CSequence_FindNamedData(&g_sequence, "Replay");
    ReplayFile *old = copy;

    copy = NULL;
    for (int i = 0; i < rr_pack_file_count(); i++) {
        if (!strcmp(rr_pack_file(i)->name, "Replay") && rr_pack_data(i) == file) {
            copy = rr_pack_clone(i);
            break;
        }
    }
    if (old)
        rr_pack_clone_free(old);
    return copy ? copy : file;
}

/* @from 0x07dff0 */
void InitReplay(CCamCtrl *r, RaceView *view, RaceView *view2, CRidgeCar *car, CRidgeCar **cars, int carCount,
                int kind, int unused, int state, int otherSet, const ReplayFile *info)
{
    CamEyeParam param;

    (void)unused;
    CCamShake_Init(&r->shake, car);
    r->modes.handler[0][0].run = CCamCtrl_PlayFrameState0;
    r->modes.handler[0][1].run = CCamCtrl_PlayFrame;
    r->modes.handler[1][0].run = CCamCtrl_PlayEventFrame;
    r->modes.handler[1][1].run = CCamCtrl_PlayFinishedFrame;
    r->param.view = view;
    r->param.prev = view2;
    r->param.car = car;
    r->param.cars = cars;
    r->param.carCount = carCount;
    r->param.kind = kind;
    r->kind = kind;
    r->curMode = CAMERA_NONE;
    r->state = state;
    r->otherDisplaySet = otherSet;
    r->sub = 0;
    r->curSub = 0;
    r->clock = 0;
    r->viewSettled = 0;
    r->shakePtr = &r->shake;
    r->curCam = r->cameras.cam[CAMERA_NONE];
    if (g_replayDisplay.startView & 1)
        r->viewChoice = CAMERA_EYE;
    else if (g_replayDisplay.startView & 2)
        r->viewChoice = CAMERA_CHASE;
    else
        r->viewChoice = CAMERA_TV;
    r->mode = r->viewChoice;
    r->drawView = view;
    r->drawView2 = view2;
    r->caughtUp = 0;
    r->clearedAtStart3220 = 0;
    r->pointCamDone = 0;
    r->fellBehind = 0;
    r->clearedAtStart3232 = 0;
    r->clearedAtStart3236 = 0;
    r->clearedAtStart3240 = 0;
    r->clearedAtStart3244 = 0;
    r->clearedAtStart3360 = 0;
    r->info = info ? info : CopyReplayFile();
    r->cameraChanged = 0;
    r->list = 0;
    g_tvLap = 0;
    r->bestLap = car->base.course.lap - 1;
    r->bestDistance = 0;
    r->cameraPlaced = 0;
    view->lapsDone = 0;
    view->shotValue740 = 0;
    view->cameraMode = r->curMode;
    view->fov = 0.785375f;
    view->coursePos = 0;
    view->eyeKept.x = 0;
    view->eyeKept.y = 0;
    view->eyeKept.z = 0;
    view->lensValue724 = 0;
    gfx_cut();

    param.base = r->param;
    param.replay = r->info;
    param.unread28 = 0;
    param.shake = r->shakePtr;
    for (int i = 0; i < CAMERA_COUNT; i++) {
        CCamProto *cam = r->cameras.cam[i];

        if (cam)
            cam->vt->Set(cam, &param.base);
    }
    r->openingClock = 0;
    g_tvClock = 0;
    if (r->kind) {
        r->openingLength = r->info->raceEnd;
        g_tvLap = 8;
    } else {
        r->openingLength = r->info->length0;
        g_tvLap = 7;
    }
    r->modes.tvCam = &r->cameras.tv;
    r->modes.chaseCam = r->cameras.cam[CAMERA_CHASE];
    PlaceEventCameras(r, r->info->opening, r->info->spots, r->info->zones);
    /* The second list is in no file of the game. The original then walks the file's head as if it were one,
       which places nothing. */
    if (r->info->events2)
        PlaceEventCameras(r, r->info->events2, r->info->spots, r->info->zones);
    for (int i = 0; i < 7; i++)
        PlaceEventCameras(r, r->info->lap[i].events, r->info->spots, r->info->zones);
    for (int i = 0; i < 7; i++)
        PlaceCameraTracks(r, r->info->lap[i].track);
}

/* @from 0x07e3a8
   The distances along the course of the spots and zones a list uses: worked out from their places when the
   file leaves them negative. */
void PlaceEventCameras(CCamCtrl *r, ReplayEvent *ev, BurialPoint *spots, SceneryPoint *zones)
{
    CourseAreas *ar = &g_courseAreas;

    (void)r;
    for (; ev->time >= 0.0f; ev++) {
        if (ev->mode == CAMERA_BESIDE) {
            BurialPoint *p = &spots[ev->sub];

            if (p->dist < 0.0f)
                p->dist = (float)CourseAreas_FindNearestPoint(ar, p->pos.x, p->pos.z);
            else
                p->dist = CourseAreas_WrapDistance(ar, p->dist);
        } else if (ev->mode == CAMERA_SCENERY) {
            SceneryPoint *p = &zones[ev->sub];

            if (p->dist0 < 0.0f) {
                p->dist0 = (float)CourseAreas_FindNearestPoint(ar, p->pos.x, p->pos.z);
                p->dist1 = (float)CourseAreas_FindNearestPoint(ar, p->pos1.x, p->pos1.z);
            } else if (p->dist1 < 0.0f) {
                p->dist0 = CourseAreas_WrapDistance(ar, p->dist0);
                p->dist1 = p->dist0;
            }
        }
    }
}

/* @from 0x07e568
   The same for the shots of a TV list: where a shot stands and where its glide ends. A place that is given
   on the course has its distance in z. */
void PlaceCameraTracks(CCamCtrl *r, ReplayTrackRef *list)
{
    CourseAreas *ar = &g_courseAreas;

    (void)r;
    for (; list->time >= 0.0f; list++) {
        TVShot *t = list->shot;

        if (t->dist0 < 0.0f) {
            if (t->fixed == 0)
                t->dist0 = (float)CourseAreas_FindNearestPoint(ar, t->pos.x, t->pos.z);
            else if (t->fixed == 1)
                t->dist0 = t->pos.z;
            if (t->dist1 < 0.0f) {
                if (t->glide.cruise == 0)
                    t->dist1 = t->dist0;
                else if (t->glide.retarget == 0)
                    t->dist1 = (float)CourseAreas_FindNearestPoint(ar, t->glide.tgt.x, t->glide.tgt.z);
                else if (t->glide.retarget == 1)
                    t->dist1 = t->glide.tgt.z;
            }
        } else if (t->dist1 < 0.0f) {
            t->dist1 = t->dist0;
        }
    }
}

/* @from 0x07e6d0 */
void ResetReplay(CCamCtrl *r)
{
    CCamShake_Reset(&r->shake);
    for (int i = 0; i < CAMERA_COUNT; i++) {
        CCamProto *cam = r->cameras.cam[i];

        if (cam)
            cam->vt->Reset(cam);
    }
}

/* Puts the camera asked for in place of the one in use. */
static void ChangeCamera(CCamCtrl *r, int32_t arg)
{
    r->cameraChanged = 1;
    if (r->curCam)
        r->curCam->vt->Stop(r->curCam);
    r->curMode = r->mode;
    r->curSub = r->sub;
    r->curCam = r->cameras.cam[r->mode & 0xffff];
    if (r->curCam)
        r->curCam->vt->Start(r->curCam, &arg);
    gfx_cut();
}

/* Which mount, place or shot the event asks for. */
static int32_t EventArg(const CCamCtrl *r)
{
    return r->mode >> 16 ? (r->mode >> 16) - 1 : r->ev->sub;
}

/* @from 0x07e73c
   A tick of the scenery before the race. A paused game stands still. */
int StepOpeningScenery(CCamCtrl *r)
{
    const ReplayEvent *ev;
    int32_t i = 0;

    if (g_mainLoopJob->pauseMenuOpen || g_mainLoopJob->paused)
        return 0;
    if (r->openingClock == 0)
        r->modes.tvCam->timedMode = 1;
    ev = r->info->opening;
    while (ev[i + 1].time >= 0.0f && ev[i + 1].time < (float)r->openingClock)
        i++;
    g_currentOverlay->startLevel = i + 1;
    r->ev = &ev[i];
    r->mode = r->ev->mode;
    r->sub = r->ev->sub;
    if (r->mode != r->curMode || r->sub != r->curSub)
        ChangeCamera(r, EventArg(r));
    else
        r->cameraChanged = 0;
    r->curCam->vt->ApplyToView(r->curCam);
    r->openingClock += 5;
    SetCamera(r->drawView);
    r->cameraPlaced = 1;
    if (r->cameraChanged)
        r->drawView->cameraCut = 1;
    if (r->openingClock >= 3 &&
        (r->openingLength < r->openingClock || CCustomController_PressedCircleOrCross(&g_pad[0]))) {
        r->curMode = CAMERA_NONE;
        r->mode = r->kind ? CAMERA_TV : CAMERA_EYE;
        if (r->openingClock <= r->openingLength && CCustomController_PressedCircleOrCross(&g_pad[0]))
            return 2;
        return 1;
    }
    return 0;
}

/* @from 0x07ea64
   A tick of the race's cameras; a paused game keeps the view it has. */
void PlayReplay(CCamCtrl *r)
{
    if (!g_mainLoopJob->pauseMenuOpen && !g_mainLoopJob->paused) {
        CCamShake_Update(&r->shake);
        r->modes.handler[r->kind][r->state].run(r);
        if (r->drawView2)
            r->drawView2->followDistance = r->drawView2->coursePos;
    }
    SetCamera(r->param.view);
}

/* @from 0x07ebc4 */
void ReplayNothing1(CCamCtrl *r)
{
    (void)r;
}

/* @from 0x07ebcc */
void ReplayNothing2(CCamCtrl *r)
{
    (void)r;
}

/* @from 0x07ebd4 */
void ReplayNothing3(CCamCtrl *r)
{
    (void)r;
}

static uint32_t DisplayFlag(const CCamCtrl *r)
{
    return r->otherDisplaySet ? DISPLAY_VIEW_0_OTHER : DISPLAY_VIEW_0;
}

/* @from 0x07ebdc
   The camera button changes between the two driving views, and the choice is remembered. */
void ToggleReplayView(CCamCtrl *r)
{
    if (!CCustomController_ActionPressed(&g_pad[0], 5))
        return;
    if (r->curMode == CAMERA_EYE) {
        r->mode = CAMERA_CHASE;
        g_replayDisplay.flags &= ~DisplayFlag(r);
    } else if (r->curMode == CAMERA_CHASE) {
        r->mode = CAMERA_EYE;
        g_replayDisplay.flags |= DisplayFlag(r);
    }
}

/* @from 0x07eca8 */
void ReplayListChosen(CCamCtrl *r)
{
    (void)r;
}

/* @from 0x07ecb0 */
void ReplayNothing4(CCamCtrl *r)
{
    (void)r;
}

/* @from 0x07ecb8
   The TV camera shows the cars on the grid first; then the player's own view comes. */
void StepReplayOverlay(CCamCtrl *r)
{
    AdvanceReplayClock(r);
    if (r->clock < r->info->length) {
        r->modes.tvCam->timedMode = 1;
        r->list = 0;
        g_tvClock = (float)r->clock;
        g_tvLap = 0;
        r->mode = CAMERA_TV;
        r->modes.tvCam->base.vt->Step(&r->modes.tvCam->base);
        g_currentOverlay->startLevel = OVERLAY_SLIDES_IN;
        return;
    }
    if (r->clock == r->info->length || (r->info->length == 0 && r->viewSettled == 0)) {
        r->viewSettled = 1;
        r->mode = g_replayDisplay.flags & DisplayFlag(r) ? CAMERA_EYE : CAMERA_CHASE;
        r->modes.tvCam->timedMode = 0;
    }
    r->modes.chaseCam->vt->Step(r->modes.chaseCam);
    g_currentOverlay->startLevel = OVERLAY_SHOWN;
}

/* @from 0x07edd4 */
void SwitchReplayCamera(CCamCtrl *r)
{
    if (r->mode == r->curMode)
        return;
    r->param.view->cameraCut = 1;
    gfx_cut();
    if (r->curCam)
        r->curCam->vt->Stop(r->curCam);
    r->curMode = r->mode;
    r->curCam = r->cameras.cam[r->mode];
    r->curCam->vt->Start(r->curCam, NULL);
}

/* @from 0x07ee5c */
void AdvanceReplayClock(CCamCtrl *r)
{
    if (r->clock < 1260000)
        r->clock += 5;
}

/* @from 0x07ee80 0x07eec8
   A tick while driving. The original has it twice, once for each state. */
void CCamCtrl_PlayFrame(CCamCtrl *self)
{
    ToggleReplayView(self);
    StepReplayOverlay(self);
    SwitchReplayCamera(self);
    self->curCam->vt->ApplyToView(self->curCam);
}

void CCamCtrl_PlayFrameState0(CCamCtrl *self)
{
    CCamCtrl_PlayFrame(self);
}

/* @from 0x07ef10
   How far the car has come at most, and whether it has fallen more than 40 road points behind that and
   caught up again. The lists run by the best distance, so that a car that turns back changes no camera. */
void TrackReplayProgress(CCamCtrl *r)
{
    const CarPhys *road = &r->param.car->base.course;
    int32_t lap = road->lap;
    float t = road->courseT;

    if (r->clock < r->info->length) {
        r->list = 0;
        return;
    }
    if (r->bestLap < lap) {
        r->bestDistance = t;
        r->bestLap = lap;
    } else if (r->bestLap == lap && r->bestDistance < t) {
        r->bestDistance = t;
    }
    if (r->fellBehind == 0 && CourseAreas_GetRingDistance(&g_courseAreas, t, r->bestDistance) < -40.0f)
        r->fellBehind = 1;
    if (r->fellBehind && lap >= r->bestLap && r->bestDistance <= t) {
        r->caughtUp = 1;
        r->fellBehind = 0;
        r->modes.tvCam->fixedMode = 0;
    }
    r->list = rr_mini(r->bestLap + 2, 2);
}

/* @from 0x07f04c
   The camera beside the course hands over to the TV camera once the car has come to it. */
void UpdatePointCamera(CCamCtrl *r)
{
    if (r->mode == CAMERA_BESIDE && r->sub == r->curSub) {
        if (CCamBurial_IsFollowedCarInView((CCamBurial *)r->cameras.cam[CAMERA_BESIDE]))
            r->pointCamDone = 1;
        if (r->pointCamDone)
            r->mode = CAMERA_TV;
        return;
    }
    r->pointCamDone = 0;
}

/* @from 0x07f0bc */
void SwitchEventCamera(CCamCtrl *r)
{
    if (r->mode == r->curMode && r->sub == r->curSub)
        r->cameraChanged = 0;
    else
        ChangeCamera(r, r->list ? EventArg(r) : 0);
}

/* @from 0x07f194
   A car that fell behind is shown from its own first mount. */
void EndReplayFrame(CCamCtrl *r)
{
    r->modes.tvCam->base.vt->Step(&r->modes.tvCam->base);
    r->modes.chaseCam->vt->Step(r->modes.chaseCam);
    r->cameraChanged = 0;
    UpdatePointCamera(r);
    if (r->viewChoice == CAMERA_TV && r->fellBehind)
        r->mode = 1 << 16 | CAMERA_ON_BOARD;
    SwitchEventCamera(r);
    r->curCam->vt->ApplyToView(r->curCam);
    if (r->cameraChanged)
        r->param.view->cameraCut = 1;
}

/* Goes on to the last event that began before the clock, and takes its camera. */
static void FollowEvents(CCamCtrl *r, float clock)
{
    while (r->ev[1].time >= 0.0f && r->ev[1].time < clock)
        r->ev++;
    r->mode = r->ev->mode;
    r->sub = r->ev->sub;
}

static int32_t ListLap(const CCamCtrl *r)
{
    int32_t n = rr_maxi(r->list, 0);

    return n >= 10 ? 6 : n;
}

/* @from 0x07f240
   A tick of the replay from the start of the race. */
void CCamCtrl_PlayEventFrame(CCamCtrl *self)
{
    AdvanceReplayClock(self);
    TrackReplayProgress(self);
    if (self->list == 0) {
        self->mode = CAMERA_TV;
        self->modes.tvCam->timedMode = 1;
        self->ev = NULL;
        g_currentOverlay->startLevel = OVERLAY_SLIDES_IN;
    } else {
        self->ev = self->info->lap[self->list].events;
        self->modes.tvCam->timedMode = 0;
        g_currentOverlay->startLevel = OVERLAY_SHOWN;
    }
    ReplayListChosen(self);
    if (self->viewChoice == CAMERA_TV && self->list)
        FollowEvents(self, self->bestDistance);
    if (self->list == 0)
        g_tvClock = (float)self->clock;
    else
        g_tvClock = self->bestDistance;
    g_tvLap = ListLap(self);
    EndReplayFrame(self);
}

/* @from 0x07f3b4
   A tick after the player's finish: the lists run by the clock until the time the file gives, then by the
   distance. */
void CCamCtrl_PlayFinishedFrame(CCamCtrl *self)
{
    AdvanceReplayClock(self);
    TrackReplayProgress(self);
    self->modes.tvCam->timedMode = 0;
    self->ev = self->info->lap[self->list].events;
    ReplayListChosen(self);
    if (self->viewChoice == CAMERA_TV) {
        if (self->clock < self->info->raceEnd && self->state != 1)
            FollowEvents(self, (float)self->clock);
        else
            FollowEvents(self, self->bestDistance);
    }
    g_tvClock = self->bestDistance;
    g_tvLap = ListLap(self);
    EndReplayFrame(self);
}
