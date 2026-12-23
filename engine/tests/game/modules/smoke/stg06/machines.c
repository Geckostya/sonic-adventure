/* modules/stg06/machines.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/machines.c"

#include "src/smoke/smoke.h"

TEST(meka_step_runs)
{
    smoke_run(meka_step, 60);
}

TEST(tutu_step_runs)
{
    smoke_run(tutu_step, 60);
}
