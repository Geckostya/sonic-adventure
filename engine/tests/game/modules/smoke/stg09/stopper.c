/* modules/stg09/stopper.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/stopper.c"

#include "src/smoke/smoke.h"

TEST(stopper_c_step_runs)
{
    smoke_run(stopper_c_step, 60);
}

TEST(stopper_l_step_runs)
{
    smoke_run(stopper_l_step, 60);
}

TEST(stopper_r_step_runs)
{
    smoke_run(stopper_r_step, 60);
}
