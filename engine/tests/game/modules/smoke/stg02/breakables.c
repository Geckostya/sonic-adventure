/* modules/stg02/breakables.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/breakables.c"

#include "src/smoke/smoke.h"

TEST(windy_breakable_step_runs)
{
    smoke_run(windy_breakable_step, 60);
}

TEST(windy_breakable_cube_step_runs)
{
    smoke_run(windy_breakable_cube_step, 60);
}
