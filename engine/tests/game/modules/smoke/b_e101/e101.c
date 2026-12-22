/* modules/b_e101/e101.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_e101/e101.c"

#include "src/smoke/smoke.h"

TEST(e101_step_runs)
{
    smoke_run(e101_step, 60);
}

TEST(e101_sky_step_runs)
{
    smoke_run(e101_sky_step, 60);
}
