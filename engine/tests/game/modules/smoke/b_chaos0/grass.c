/* modules/b_chaos0/grass.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos0/grass.c"

#include "src/smoke/smoke.h"

TEST(chaos0_grass_0_step_runs)
{
    smoke_run(chaos0_grass_0_step, 60);
}

TEST(chaos0_grass_1_step_runs)
{
    smoke_run(chaos0_grass_1_step, 60);
}

TEST(chaos0_grass_2_step_runs)
{
    smoke_run(chaos0_grass_2_step, 60);
}

TEST(chaos0_grass_3_step_runs)
{
    smoke_run(chaos0_grass_3_step, 60);
}
