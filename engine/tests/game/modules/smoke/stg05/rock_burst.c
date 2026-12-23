/* modules/stg05/rock_burst.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/rock_burst.c"

#include "src/smoke/smoke.h"

TEST(ex_rock_step_runs)
{
    smoke_run(ex_rock_step, 60);
}

TEST(rock_burst_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    rock_burst_create();
    smoke_frames(60);
}
