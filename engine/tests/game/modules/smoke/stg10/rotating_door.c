/* modules/stg10/rotating_door.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/rotating_door.c"

#include "src/smoke/smoke.h"

TEST(rotating_door_step_runs)
{
    smoke_run(rotating_door_step, 60);
}
