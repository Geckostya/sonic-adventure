/* modules/stg04/missile.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/missile.c"

#include "src/smoke/smoke.h"

TEST(highway_missile_step_runs)
{
    fault_zeros = 1;
    smoke_run(highway_missile_step, 60);
}
