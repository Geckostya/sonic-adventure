/* modules/al_race/sky.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/sky.c"

#include "src/smoke/smoke.h"

TEST(race_sky_step_runs)
{
    smoke_run(race_sky_step, 60);
}
