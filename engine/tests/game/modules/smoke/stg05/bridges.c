/* modules/stg05/bridges.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/bridges.c"

#include "src/smoke/smoke.h"

TEST(mountain_bridge_1_step_runs)
{
    smoke_run(mountain_bridge_1_step, 60);
}

TEST(mountain_bridge_2_step_runs)
{
    smoke_run(mountain_bridge_2_step, 60);
}

TEST(mountain_bridge_3_step_runs)
{
    smoke_run(mountain_bridge_3_step, 60);
}

TEST(mountain_bridge_4_step_runs)
{
    smoke_run(mountain_bridge_4_step, 60);
}
