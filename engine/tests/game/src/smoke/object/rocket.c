/* src/object/rocket.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/rocket.c"

#include "src/smoke/smoke.h"

TEST(rocket_h_step_runs)
{
    fault_zeros = 1;
    smoke_run(rocket_h_step, 60);
}

TEST(rocket_hs_step_runs)
{
    smoke_run(rocket_hs_step, 60);
}

TEST(rocket_v_step_runs)
{
    fault_zeros = 1;
    smoke_run(rocket_v_step, 60);
}

TEST(rocket_vs_step_runs)
{
    smoke_run(rocket_vs_step, 60);
}

TEST(rocket_reset_runs)
{
    smoke_boot();
    rocket_reset();
    smoke_frames(60);
}
