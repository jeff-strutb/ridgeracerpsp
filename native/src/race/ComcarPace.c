/* How a computer's car builds up its nitro while it is near the player's car, and when it uses it: one car
 * at a time. */
#include "race/ComcarPace.h"

/* @from 0x0fd3fc
   The pace fades by itself and builds up at the distance from the player that suits the car: 5 to 45 metres
   behind, beside, or 5 to 45 metres ahead; and faster within 25 metres while the player's nitro starts. At
   18000 the car uses a nitro, if it has one left, no other car is using one, it drives straight on its four
   wheels and the player is not right in front. The next car may after 7 seconds, this one after 15. */
void StepComcarPace(CRidgeComcar *car)
{
    CRidgeCar *c = &car->base;
    const CCarDyn *ph = &c->base.dynamics;
    const CCarDyn *player;
    float ahead, side;

    if (c->paceOn == 0)
        return;
    c->input.word &= ~(uint32_t)DRIVE_NITRO;
    c->pace *= 0.995f;
    player = &g_playerCar->base.dynamics;
    ahead = (float)(ph->distance - player->distance);
    side = ph->sideMetres - player->sideMetres;
    switch (c->nitroTrigger) {
    case 0:
        if (ahead < -500.0f && -4500.0f < ahead)
            c->pace += 200.0f;
        break;
    case 1:
        if (ahead < 2000.0f && -2000.0f < ahead)
            c->pace += 100.0f;
        break;
    case 2:
        if (ahead < 4500.0f && 500.0f < ahead)
            c->pace += 200.0f;
        break;
    }
    if (ahead < 2500.0f && -2500.0f < ahead && g_playerCar->nitroState == 1)
        c->pace += 500.0f;

    if (0.0f < car->catchUpTime) {
        car->catchUpTime -= 0.016666668f;
        if (car->catchUpTime < 8.0f && car->catchUp != 0) {
            g_comcarCatchUp = 0;
            car->catchUp = 0;
        }
        if (!(0.0f < car->catchUpTime))
            car->catchUpTime = 0.0f;
        return;
    }

    if (c->nitroFreq == 0)
        return;
    /* Below zero it has as many as it likes and does not wait for the others. */
    if (g_comcarCatchUp != 0 && c->nitroFreq >= 0)
        return;
    if (c->pace < 18000.0f)
        return;
    if (ph->drive.com.wobbling != 0)
        return;
    if (ph->wheelsDown != 4)
        return;
    if (ahead < 0.0f && side < 2.0f && -2.0f < side)
        return;
    c->nitroFreq--;
    car->catchUpTime = 15.0f;
    g_comcarCatchUp = 1;
    c->pace = 0.0f;
    car->catchUp = 1;
    c->input.word |= DRIVE_NITRO;
}

/* The two words before a driven car's engine have a constructor and a destructor that do nothing. */

/* @from 0x0fd6c4 */
void CarDriveBlockConstructBase(void)
{
}

/* @from 0x0fd6cc */
void CarDriveBlockConstruct(void)
{
}

/* @from 0x0fd6d4 */
void CarDriveBlockDestructBase(void)
{
}

/* @from 0x0fd6dc */
void CarDriveBlockDestruct(void)
{
}

/* @from 0x0fd6e4 */
void CarDriveBlockSetWords(int32_t rec[2], int a, int b)
{
    rec[0] = a;
    rec[1] = b;
}
