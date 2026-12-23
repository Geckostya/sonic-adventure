/* modules/stg09/banju_door.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/banju_door.c"

#include "src/smoke/smoke.h"

TEST(banju_door_step_runs)
{
    smoke_run(banju_door_step, 60);
}
