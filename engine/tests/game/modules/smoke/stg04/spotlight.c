/* modules/stg04/spotlight.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/spotlight.c"

#include "src/smoke/smoke.h"

TEST(spotlight_step_runs)
{
    smoke_run(spotlight_step, 60);
}
