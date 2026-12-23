/* modules/b_chaos0/chaos0.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos0/chaos0.c"

#include "src/smoke/smoke.h"

TEST(chaos0_step_runs)
{
    smoke_run(chaos0_step, 60);
}

TEST(chaos0_music_wait_step_runs)
{
    smoke_run(chaos0_music_wait_step, 60);
}

TEST(chaos0_sky_step_runs)
{
    smoke_run(chaos0_sky_step, 60);
}
