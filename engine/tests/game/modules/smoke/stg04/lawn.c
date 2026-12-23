/* modules/stg04/lawn.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/lawn.c"

#include "src/smoke/smoke.h"

TEST(lawn_1_step_runs)
{
    smoke_run(lawn_1_step, 60);
}

TEST(lawn_2_step_runs)
{
    smoke_run(lawn_2_step, 60);
}
