/* modules/stg12/toilet_door.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/toilet_door.c"

#include "src/smoke/smoke.h"

TEST(toilet_door_step_runs)
{
    smoke_run(toilet_door_step, 60);
}
