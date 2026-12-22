/* modules/stg06/missile_spot.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/missile_spot.c"

#include "src/smoke/smoke.h"

TEST(missile_spot_step_runs)
{
    smoke_run(missile_spot_step, 60);
}
