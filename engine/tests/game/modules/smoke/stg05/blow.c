/* modules/stg05/blow.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/blow.c"

#include "src/smoke/smoke.h"

TEST(blow_step_runs)
{
    smoke_run(blow_step, 60);
}

TEST(blow_2_step_runs)
{
    smoke_run(blow_2_step, 60);
}
