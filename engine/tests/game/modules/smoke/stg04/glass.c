/* modules/stg04/glass.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/glass.c"

#include "src/smoke/smoke.h"

TEST(glass_step_runs)
{
    smoke_run(glass_step, 60);
}

TEST(glass_2_step_runs)
{
    smoke_run(glass_2_step, 60);
}
