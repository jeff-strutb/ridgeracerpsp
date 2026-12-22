/* CarDriveStep.c: what the driver's controls do to a car in a tick: gas, brakes, steering, the slide and
 * the nitro it earns. */
#include "race/CarDriveStep.h"

#include "race/CarMatrix.h"
#include "race/MapManager.h"
#include "race/RaceRandom.h"

#define FRAME_TIME 0.0166666675f
#define PEDAL_STEP 0.0833333358f        /* a pedal takes twelve frames to the floor */

static inline float Size(float x)
{
    return x < 0.0f ? -x : x;
}

/* @from 0x0fd6f8
   The drive step of a gripping car: the nose turns by what the travel angle is ahead of it, the turn of
   the way it goes falls to a sixth, and the car goes over to sliding when the tyres push sideways
   above 100 km/h, unless a hit with a wall came first and the push has not ended since. */
void CarGripDriveStep(CRidgeCar *car)
{
    CCarDyn *dyn = &car->base.dynamics;
    CarDrive *drive = &dyn->drive;

    if (dyn->frontDown != 0) {
        float r = AngleDifference(dyn->travelAngle, dyn->yawRate);
        if (FRAME_TIME < car->limits.tuning->responseTime)
            dyn->yawRate = dyn->yawRate + (r * FRAME_TIME) * car->steerRate;
        else
            dyn->yawRate = dyn->yawRate + r;
    }
    car->slipRatio = 0.0f;
    dyn->slide = dyn->slide * FRAME_TIME * 10.0f;
    if (dyn->turning != 0) {
        if (drive->my.slideArmed == 0) {
            if (27.7800007f < dyn->speed)
                drive->sliding = CARDRIVE_SLIDE;
        }
    } else {
        drive->my.slideArmed = 0;
    }
    if (dyn->collided != 0)
        drive->my.slideArmed = 1;
}

static void EndSlide(CRidgeCar *car)
{
    car->base.dynamics.drive.sliding = CARDRIVE_GRIP;
    car->engine.grip = 1.0f;
}

/* @from 0x0fd80c
   The drive step of a sliding car: turns the nose toward the travel angle, slowly against the slide and at
   the car's own rate into it, and within 3 degrees a frame; bends the way it goes to the road ahead and
   sets the grip; ends the slide when the car is slow, straight or not steered; and works out the slip and
   the nitro it earns. */
void CarSlideDriveStep(CRidgeCar *car, const DriveBits *bits)
{
    CCarDyn *dyn = &car->base.dynamics;
    CarEngine *engine = &car->engine;
    const CarSpec *tuning = dyn->drive.my.tuning;
    float turn, share, over, full, fade;

    if (dyn->frontDown != 0) {
        if (dyn->slipAngle < 0.0f ? 0.0f < dyn->travelAngle : dyn->travelAngle < 0.0f) {
            if (FRAME_TIME < car->limits.tuning->responseTime)
                dyn->yawRate = dyn->yawRate + dyn->travelAngle * FRAME_TIME * car->steerRate * 0.1f;
            else
                dyn->yawRate = dyn->yawRate + dyn->travelAngle * 0.1f;
        } else {
            dyn->yawRate = dyn->yawRate + dyn->travelAngle * tuning->counterRate * FRAME_TIME * car->steerRate;
        }
    }

    /* With the gas on, the nose is pulled further round while it points against its turn. */
    if (dyn->wheelsDown > 1) {
        turn = dyn->yawRate * FRAME_TIME * tuning->param.pullBack;
        turn = turn * engine->pedal;
        if (Size(dyn->slipAngle) < 0.785398185f) {
            if (dyn->yawRate < 0.0f ? 0.0f < dyn->slipAngle : dyn->slipAngle < 0.0f)
                dyn->yawRate = dyn->yawRate + turn;
        }
    }
    dyn->yawRate = dyn->yawRate < 0.0523598827f ? dyn->yawRate : 0.0523598827f;
    dyn->yawRate = -0.0523598827f < dyn->yawRate ? dyn->yawRate : -0.0523598827f;

    turn = AngleDifference(CarAngleToRoadAhead(car, 2), dyn->turnAngle);
    if (dyn->wheelsDown != 0) {
        float blend;
        if (0.0f < tuning->param.pullBack) {
            float push = Size(dyn->slipAngle);
            float bent = push < 0.785398185f ? push : 0.785398185f;
            share = bent / 1.57079637f;
            blend = (1.0f - tuning->turnShare) + share * tuning->turnShare;
            dyn->slide = turn * FRAME_TIME * tuning->turnRate * blend;
            engine->grip = (0.5f - share) + 0.2f;
        } else {
            share = (dyn->sideShare + 1.0f) * 0.5f;
            blend = (1.0f - tuning->turnShare) + share * tuning->turnShare;
            dyn->slide = turn * FRAME_TIME * tuning->turnRate * blend;
            engine->grip = 1.0f;
        }
    } else {
        dyn->slide = 0.0f;
    }

    if (dyn->turning == 0) {
        if (Size(dyn->yawRate) < car->limits.straightAngle * 0.1f) {
            if (1.38889003f < dyn->speed)
                EndSlide(car);
        }
        if (Size((float)bits->steer) <= 100.0f) {
            if (Size(dyn->slipAngle) < car->limits.straightAngle)
                EndSlide(car);
        }
        if (dyn->speed < 27.7800007f)
            EndSlide(car);
    }
    if (dyn->speed < 2.77778006f)
        EndSlide(car);

    /* The slip: how far the slide is past the tyres' best angle, faded in between 50 and 100 km/h. */
    over = Size(dyn->slipAngle);
    if (1.57079637f <= over)
        over = 3.14159274f - over;
    full = tuning->slipLimit * 3.14159274f / 180.0f;
    over = over - full;
    car->slipRatio = over / full + 0.4f;
    if (27.7777996f < dyn->speed)
        fade = 1.0f;
    else if (dyn->speed < 13.8888998f)
        fade = 0.0f;
    else
        fade = dyn->speed * 0.8f * 0.0359999985f + 0.2f;
    car->slipRatio = car->slipRatio * fade;
    car->slipRatio = 0.0f < car->slipRatio ? car->slipRatio : 0.0f;
    car->slipRatio = car->slipRatio < 1.0f ? car->slipRatio : 1.0f;

    /* The nitro: more of it the faster the slide, none while a bottle burns. */
    if (car->nitroState == 0 || car->nitroState == 3) {
        float speed = dyn->speed;
        if (speed < car->nitro.lowSpeed) {
            share = car->nitro.gripFloor;
        } else if (car->nitro.highSpeed < speed) {
            share = 1.0f;
        } else {
            float low = car->nitro.gripFloor;
            share = speed - car->nitro.lowSpeed;
            if (!(0.0f < share))
                share = 0.0f;
            share = share * car->gripSpeedGain;
            share = low + (1.0f - low) * share;
        }
        car->boostCharge = car->boostCharge + car->nitro.chargeRate * share;
        car->boostCharge = car->boostCharge < 300.0f ? car->boostCharge : 300.0f;
    }
}

/* @from 0x0fddf8
   The turn of the way the car goes, by the road's angle two points ahead: 0 off the ground. */
void CarSetTurnCorrection(CRidgeCar *car)
{
    CCarDyn *dyn = &car->base.dynamics;
    float r = AngleDifference(CarAngleToRoadAhead(car, 2), dyn->turnAngle);

    if (dyn->wheelsDown != 0)
        dyn->slide = r * 0.15000000596f;
    else
        dyn->slide = 0.0f;
}

/* @from 0x0fde50
   How much of the side force's limit the weight shifted by the car's acceleration uses, with its sign. */
void CarCalcSideShare(CRidgeCar *car)
{
    CCarDyn *dyn = &car->base.dynamics;
    const Vec4 *mount = &car->wheels.wheel[0].mount;
    float n = -dyn->force.z * dyn->mass * mount->y / mount->z;
    float limit = dyn->mass * 0.5f * 9.8000001907f * car->limits.tuning->sideGrip;
    float a = Size(n);
    float c = a < limit ? a : limit;

    if (n < 0.0f)
        c = -c;
    dyn->sideShare = c / limit;
}

/* @from 0x0fdee0
   Steers the car: moves the travel angle by the stick, up to the limit for the stick's size, or lets it
   fall back to a fifth a frame, then runs the drive step of a gripping or a sliding car. */
void CarSteerStep(CRidgeCar *car, const DriveBits *bits)
{
    CCarDyn *dyn = &car->base.dynamics;
    CarLimits *lim = &car->limits;
    float stick = Size((float)bits->steer);

    lim->leftLimit = lim->leftGain * stick / 127.0f;
    lim->rightLimit = lim->rightGain * stick / 127.0f;
    if (bits->steer != 0) {
        if (bits->steer < 0) {
            dyn->travelAngle = dyn->travelAngle + lim->leftStep;
            dyn->travelAngle = dyn->travelAngle < lim->leftLimit ? dyn->travelAngle : lim->leftLimit;
        } else {
            dyn->travelAngle = dyn->travelAngle + lim->rightStep;
            dyn->travelAngle = lim->rightLimit < dyn->travelAngle ? dyn->travelAngle : lim->rightLimit;
        }
    } else {
        dyn->travelAngle = dyn->travelAngle * 0.200000018f;
    }
    if (lim->leftLimit != 0.0f) {
        lim->used = dyn->travelAngle / lim->leftLimit;
        lim->used = lim->used < 0.0f ? -lim->used : lim->used;
        lim->used = lim->used < 1.0f ? lim->used : 1.0f;
    } else {
        lim->used = 0.0f;
    }

    switch (dyn->drive.sliding) {
    case CARDRIVE_GRIP:
        CarGripDriveStep(car);
        break;
    case CARDRIVE_SLIDE:
        CarSlideDriveStep(car, bits);
        break;
    }
    if (car->nitroSupply == NITRO_ENDLESS)
        car->boostCharge = 300.0f;
}

/* @from 0x0fe064
   The angle from the car's way to the road k points ahead of it (behind, when it faces against the
   course), at the car's own distance from the course line. */
float CarAngleToRoadAhead(CRidgeCar *car, int k)
{
    CCarDyn *dyn = &car->base.dynamics;
    CourseAreas *areas = &g_mapManager.areas;
    Vec4 v, way = { 0.0f, 0.0f, 0.0f, 1.0f }, local = { 0.0f, 0.0f, 0.0f, 1.0f };
    float d = car->base.course.courseT + (float)(dyn->reversed != 0 ? -k : k);

    d = CourseAreas_WrapDistance(areas, d);
    CourseAreas_GetRoadPosition(areas, &v.x, &v.y, &v.z, car->base.course.lateral, d);
    v.y = -v.y;
    v.z = -v.z;
    v.w = 1.0f;
    Vec3ScaleSelf(&v, 0.001f);
    Vec3SubInl(&way, &v, &dyn->pos);
    Vec3TransformM100(&local, &dyn->matBody, &way);
    return Atan2Poly(local.z, local.x);
}

/* @from 0x0fe1b8
   The gas pedal: it goes down to the control's place in at most twelve frames and comes up at once. The
   engine gets its square; none during a shift up, and in a shift down with the pedal up it is blipped. */
void CarGasStep(CRidgeCar *car, const DriveBits *bits)
{
    CarEngine *e = &car->engine;
    float input = (float)bits->gas / 7.0f;

    e->gasInput = input;
    if (bits->gas != 0) {
        float t = e->pedal + PEDAL_STEP;
        e->pedal = input < t ? input : t;
        e->gas = e->pedal;
        if (e->shift == GEAR_UP)
            e->gas = 0.0f;
    } else if (e->shift == GEAR_DOWN) {
        float t = e->gas + PEDAL_STEP;
        e->gas = t < 1.0f ? t : 1.0f;
    } else {
        e->gas = 0.0f;
        e->pedal = 0.0f;
    }
    e->gas = e->gas * e->gas;
}

/* @from 0x0fe2a8
   The brakes: the pedal follows the control as the gas does and slows a car that touches the ground,
   fading out below 1 m/s. The discs heat by the pedal and the speed and cool by the rush of air; they glow
   from a heat of 50. The brake light goes on and off over a few frames. */
void CarBrakeStep(CRidgeCar *car, const DriveBits *bits)
{
    CCarBufferPSP *b = &car->base;
    CCarDyn *dyn = &b->dynamics;
    CarEngine *e = &car->engine;
    float pressed, rush, rush2, heat, hot, glow;

    e->brakeInput = (float)bits->brake / 7.0f;
    if (bits->brake != 0) {
        float next = e->brake + PEDAL_STEP;
        e->brake = next < e->brakeInput ? next : e->brakeInput;
        pressed = e->brake / e->brakeInput;
    } else {
        e->brake = 0.0f;
        pressed = 0.0f;
    }
    if (dyn->wheelsDown != 0) {
        float speed = Size(dyn->speed);
        float low = speed < 1.0f ? speed : 1.0f;
        float fade = 0.0f < low ? low : 0.0f;
        float force = e->spec->brakeG * 9.8000001907f * fade * e->brake;
        e->brakeForce = force;
        if (0.0f < dyn->localVel.z)
            e->brakeForce = -force;
        dyn->extForce.z = dyn->extForce.z + e->brakeForce;
    }

    rush = sqrtf(dyn->localVel.x * dyn->localVel.x + dyn->localVel.y * dyn->localVel.y +
                 dyn->localVel.z * dyn->localVel.z);
    if (rush < 2.77778006f) {
        rush = 0.0f;
    } else {
        rush = rush - 1.66666794f;
        if (55.5555992f < rush)
            rush = 1.0f;
        else
            rush = rush * 0.0240000002f;
    }
    rush2 = rush * rush;
    if (0.0f < pressed)
        car->brakeHeat = car->brakeHeat + pressed * 5.0f * rush;
    heat = car->brakeHeat;
    if (heat < 20.0f) {
        hot = 0.0f;
    } else {
        hot = heat - 20.0f;
        if (80.0f < hot)
            hot = 1.0f;
        else
            hot = hot * 0.0125000002f;
    }
    hot = hot * 2.0f + hot * rush + hot * 1.5f * rush2;
    if (30.0f < heat)
        hot = hot + 0.2f;
    car->brakeHeat = heat - hot;

    glow = (car->brakeHeat - 50.0f) * 0.02f;
    glow = glow < 0.0f ? 0.0f : glow;
    glow = 1.0f < glow ? 1.0f : glow;
    b->brakeDiscGlow = glow * 0.8999999762f;
    b->brakeDiscGlowLow = glow * 0.3499999940f;
    if (e->brake == 0.0f) {
        b->braking = 0.0f;
        b->brakeGlow = b->brakeGlow - (b->brakeGlow * 0.1299999952f + 0.0599999987f);
        b->brakeGlow = 0.0f < b->brakeGlow ? b->brakeGlow : 0.0f;
    } else {
        b->braking = 1.0f;
        b->brakeGlow = b->brakeGlow + 0.2099999934f;
        b->brakeGlow = b->brakeGlow < 1.0f ? b->brakeGlow : 1.0f;
    }
}

/* @from 0x0fe674
   The start: on the frame the car is let go, an engine held above 1000 under the shift point makes the
   wheels spin, up to three seconds, and one held within 2000 of it gives the car a push that shortens the
   spin and makes the start's grade. The grip is lost with the spin and comes back over its time. */
void CarWheelSpinStep(CRidgeCar *car)
{
    CCarDyn *dyn = &car->base.dynamics;
    CarEngine *e = &car->engine;

    if (car->lastReplayState == CAR_HELD && car->replayState == CAR_DRIVEN) {
        float top = e->spec->upRpm[0];
        float mark = top - 1000.0f;
        float share = 0.0f;
        float launch;

        if (mark < e->rpm) {
            float over = e->rpm - mark;
            if (!(over < 1000.0f))
                over = 1000.0f;
            e->spinTime = over * 0.0010000000475f * 3.0f;
            e->spinLeft = e->spinTime;
        }
        launch = e->rpm - (top - 2000.0f);
        if (e->gear == 0) {
            if (0.0f <= launch && launch <= 2000.0f) {
                Vec4 world = { 0.0f, 0.0f, 0.0f, 1.0f };
                share = launch / 1000.0f;
                share = (share < 1.0f ? share : 1.0f) * 0.5f + 0.5f;
                dyn->speed = e->axleSpeed * 0.3199999928f * share;
                dyn->localVel.z = dyn->speed;
                Vec3TransformBankE100(&world, &dyn->body.rot, &dyn->localVel);
                dyn->vel = world;
                e->spinLeft = e->spinLeft * (1.0f - share);
            }
        }
        if (share <= 0.0f)
            car->base.startGrade = 0;
        else
            car->base.startGrade = 1.0f <= share ? 2 : 1;
    }

    if (0.0f < e->spinLeft) {
        float part = e->spinLeft / e->spinTime;
        e->spinLeft = e->spinLeft - FRAME_TIME;
        e->grip = 1.0f - part;
        if (e->spinLeft < 0.0f) {
            e->spinLeft = 0.0f;
            e->grip = 1.0f;
        }
        if (0.0f < e->slip) {
            e->spinLeft = 0.0f;
            e->grip = 1.0f;
        }
    }
}

/* @from 0x0fe8a4
   All of a tick's steps, in the order they work on each other. The controls of a car that is not driven
   are cleared first; the engine's push joins the forces while a driven axle is on the ground. */
void CarDriveStep(CRidgeCar *car)
{
    CCarDyn *dyn = &car->base.dynamics;
    CarEngine *e = &car->engine;
    const DriveBits *bits = &car->input;

    if (car->replayState < 0)
        car->input.word = 0;
    CarWheelSpinStep(car);
    CarEngineStep(e, dyn->drivenDown, dyn->slipAngle, dyn->speed);
    CarEngineStepGear(e, bits->shiftUp, bits->shiftDown, dyn->wheelsDown);
    CarGasStep(car, bits);
    CarBrakeStep(car, bits);
    CarEngineStepTurboPressure(e, bits->gas);
    if (dyn->drivenDown != 0)
        dyn->extForce.z = dyn->extForce.z + e->wheelForce;
    CarCalcSideShare(car);
    CarSteerStep(car, bits);
}
