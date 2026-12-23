/* modules/b_chaos7/props.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/props.c"

#include "src/smoke/smoke.h"

TEST(chaos7_cone_step_runs)
{
    smoke_run(chaos7_cone_step, 60);
}

TEST(chaos7_prop_1_step_runs)
{
    smoke_run(chaos7_prop_1_step, 60);
}

TEST(chaos7_prop_2_step_runs)
{
    smoke_run(chaos7_prop_2_step, 60);
}

TEST(chaos7_prop_3_step_runs)
{
    smoke_run(chaos7_prop_3_step, 60);
}

TEST(chaos7_prop_4_step_runs)
{
    smoke_run(chaos7_prop_4_step, 60);
}

TEST(chaos7_prop_5_step_runs)
{
    smoke_run(chaos7_prop_5_step, 60);
}

TEST(chaos7_signal_step_runs)
{
    smoke_run(chaos7_signal_step, 60);
}

TEST(chaos7_tire_step_runs)
{
    smoke_run(chaos7_tire_step, 60);
}
