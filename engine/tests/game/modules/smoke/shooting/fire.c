/* modules/shooting/fire.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/fire.c"

#include "src/smoke/smoke.h"

TEST(fire_l_step_runs)
{
    fault_zeros = 1;
    smoke_run(fire_l_step, 60);
}

TEST(fire_l_loop_runs)
{
    smoke_boot();
    fire_l_loop(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(pom_step_runs)
{
    fault_zeros = 1;
    smoke_run(pom_step, 60);
}
