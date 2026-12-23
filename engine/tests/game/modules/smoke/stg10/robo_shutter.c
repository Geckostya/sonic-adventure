/* modules/stg10/robo_shutter.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/robo_shutter.c"

#include "src/smoke/smoke.h"

TEST(robo_shutter_step_runs)
{
    smoke_run(robo_shutter_step, 60);
}
