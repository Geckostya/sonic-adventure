/* modules/stg10/intake.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/intake.c"

#include "src/smoke/smoke.h"

TEST(intake_step_runs)
{
    smoke_run(intake_step, 60);
}
