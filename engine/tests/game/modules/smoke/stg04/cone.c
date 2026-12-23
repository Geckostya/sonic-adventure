/* modules/stg04/cone.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/cone.c"

#include "src/smoke/smoke.h"

TEST(cone_1_step_runs)
{
    smoke_run(cone_1_step, 60);
}

TEST(cone_2_step_runs)
{
    smoke_run(cone_2_step, 60);
}
