/* modules/stg09/cannon.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/cannon.c"

#include "src/smoke/smoke.h"

TEST(cannon_left_step_runs)
{
    smoke_run(cannon_left_step, 60);
}

TEST(cannon_right_step_runs)
{
    smoke_run(cannon_right_step, 60);
}
