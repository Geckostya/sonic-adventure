/* modules/stg02/dandelion.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg02/dandelion.c"

#include "src/smoke/smoke.h"

TEST(windy_dandelion_step_runs)
{
    smoke_run(windy_dandelion_step, 60);
}

TEST(windy_popo_step_runs)
{
    smoke_run(windy_popo_step, 60);
}

TEST(windy_flower_a_step_runs)
{
    smoke_run(windy_flower_a_step, 60);
}

TEST(windy_flower_b_step_runs)
{
    smoke_run(windy_flower_b_step, 60);
}

TEST(windy_grass_flower_b_step_runs)
{
    smoke_run(windy_grass_flower_b_step, 60);
}

TEST(windy_grass_flower_a_step_runs)
{
    smoke_run(windy_grass_flower_a_step, 60);
}

TEST(windy_no_child_killed_runs)
{
    smoke_boot();
    windy_no_child_killed(smoke_placed(smoke_idle));
    smoke_frames(60);
}
