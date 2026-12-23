/* modules/stg01/plants.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/plants.c"

#include "src/smoke/smoke.h"

TEST(beach_mkusa_step_runs)
{
    smoke_run(beach_mkusa_step, 60);
}

TEST(beach_bkusa_step_runs)
{
    smoke_run(beach_bkusa_step, 60);
}

TEST(beach_k2_step_runs)
{
    smoke_run(beach_k2_step, 60);
}
