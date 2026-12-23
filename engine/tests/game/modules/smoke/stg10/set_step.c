/* modules/stg10/set_step.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/set_step.c"

#include "src/smoke/smoke.h"

TEST(set_step_step_runs)
{
    smoke_run(set_step_step, 60);
}
