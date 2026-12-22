/* modules/b_chaos7/breakable.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "b_chaos7/breakable.c"

#include "src/smoke/smoke.h"

TEST(chaos7_red_car_step_runs)
{
    smoke_run(chaos7_red_car_step, 60);
}

TEST(chaos7_yellow_car_step_runs)
{
    smoke_run(chaos7_yellow_car_step, 60);
}

TEST(chaos7_blue_car_step_runs)
{
    smoke_run(chaos7_blue_car_step, 60);
}

TEST(chaos7_wall_a_step_runs)
{
    smoke_run(chaos7_wall_a_step, 60);
}

TEST(chaos7_wall_b_step_runs)
{
    smoke_run(chaos7_wall_b_step, 60);
}

TEST(chaos7_wall_c_step_runs)
{
    smoke_run(chaos7_wall_c_step, 60);
}
