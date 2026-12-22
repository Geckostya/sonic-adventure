/* modules/stg09/drop_target.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/drop_target.c"

#include "src/smoke/smoke.h"

TEST(drop_target_step_runs)
{
    smoke_run(drop_target_step, 60);
}

TEST(drop_target2_step_runs)
{
    smoke_run(drop_target2_step, 60);
}
