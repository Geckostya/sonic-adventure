/* modules/b_chaos7/road.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/road.c"

#include "src/smoke/smoke.h"

TEST(chaos7_road_0_step_runs)
{
    smoke_run(chaos7_road_0_step, 60);
}

TEST(chaos7_road_1_step_runs)
{
    smoke_run(chaos7_road_1_step, 60);
}

TEST(chaos7_road_2_step_runs)
{
    smoke_run(chaos7_road_2_step, 60);
}

TEST(chaos7_road_3_step_runs)
{
    smoke_run(chaos7_road_3_step, 60);
}

TEST(chaos7_road_4_step_runs)
{
    smoke_run(chaos7_road_4_step, 60);
}
