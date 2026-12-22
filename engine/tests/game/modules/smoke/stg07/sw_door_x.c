/* modules/stg07/sw_door_x.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/sw_door_x.c"

#include "src/smoke/smoke.h"

TEST(sw_door_x_step_runs)
{
    smoke_run(sw_door_x_step, 60);
}
