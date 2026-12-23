/* modules/b_chaos7/building.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "b_chaos7/building.c"

#include "src/smoke/smoke.h"

TEST(chaos7_gray_building_step_runs)
{
    smoke_run(chaos7_gray_building_step, 60);
}

TEST(chaos7_brown_building_step_runs)
{
    smoke_run(chaos7_brown_building_step, 60);
}

TEST(chaos7_red_building_step_runs)
{
    smoke_run(chaos7_red_building_step, 60);
}
