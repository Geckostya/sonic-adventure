/* modules/stg04/lamp.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/lamp.c"

#include "src/smoke/smoke.h"

TEST(highway_lamp_step_runs)
{
    smoke_run(highway_lamp_step, 60);
}

TEST(highway_lamp_1_step_runs)
{
    smoke_run(highway_lamp_1_step, 60);
}

TEST(highway_lamp_2_step_runs)
{
    smoke_run(highway_lamp_2_step, 60);
}
