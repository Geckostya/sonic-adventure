/* modules/stg00/practice.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg00/practice.c"

#include "src/smoke/smoke.h"

TEST(practice_step_runs)
{
    smoke_run(practice_step, 60);
}
