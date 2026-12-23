/* modules/stg09/bumper.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/bumper.c"

#include "src/smoke/smoke.h"

TEST(bumper_step_runs)
{
    smoke_run(bumper_step, 60);
}

TEST(bumper2_step_runs)
{
    smoke_run(bumper2_step, 60);
}
