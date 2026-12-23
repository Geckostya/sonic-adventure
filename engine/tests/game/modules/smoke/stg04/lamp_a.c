/* modules/stg04/lamp_a.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/lamp_a.c"

#include "src/smoke/smoke.h"

TEST(highway_lamp_a_step_runs)
{
    smoke_run(highway_lamp_a_step, 60);
}
