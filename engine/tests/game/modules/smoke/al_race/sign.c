/* modules/al_race/sign.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/sign.c"

#include "src/smoke/smoke.h"

TEST(sign_create_runs)
{
    smoke_boot();
    sign_create();
    smoke_frames(60);
}
