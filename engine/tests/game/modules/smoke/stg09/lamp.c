/* modules/stg09/lamp.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/lamp.c"

#include "src/smoke/smoke.h"

TEST(lamp_blue_step_runs)
{
    fault_zeros = 1;
    smoke_run(lamp_blue_step, 60);
}

TEST(lamp_green_step_runs)
{
    fault_zeros = 1;
    smoke_run(lamp_green_step, 60);
}

TEST(lamp_red_step_runs)
{
    fault_zeros = 1;
    smoke_run(lamp_red_step, 60);
}

TEST(lamp_yellow_step_runs)
{
    fault_zeros = 1;
    smoke_run(lamp_yellow_step, 60);
}
