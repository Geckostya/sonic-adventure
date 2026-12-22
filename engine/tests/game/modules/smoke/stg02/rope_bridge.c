/* modules/stg02/rope_bridge.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/rope_bridge.c"

#include "src/smoke/smoke.h"

TEST(windy_rope_bridge_step_runs)
{
    smoke_run(windy_rope_bridge_step, 60);
}

TEST(windy_falling_bridge_step_runs)
{
    fault_zeros = 1;
    smoke_run(windy_falling_bridge_step, 60);
}

TEST(windy_falling_bridge_2_step_runs)
{
    fault_zeros = 1;
    smoke_run(windy_falling_bridge_2_step, 60);
}

TEST(windy_sai_bridge_step_runs)
{
    smoke_run(windy_sai_bridge_step, 60);
}

TEST(windy_stbrid_step_runs)
{
    smoke_run(windy_stbrid_step, 60);
}

TEST(windy_yure_step_runs)
{
    fault_zeros = 1;
    smoke_run(windy_yure_step, 60);
}
