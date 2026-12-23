/* modules/stg09/roll.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/roll.c"

#include "src/smoke/smoke.h"

TEST(roll_step_runs)
{
    smoke_run(roll_step, 60);
}
