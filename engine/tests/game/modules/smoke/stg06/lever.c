/* modules/stg06/lever.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/lever.c"

#include "src/smoke/smoke.h"

TEST(lever_step_runs)
{
    smoke_run(lever_step, 60);
}
