/* modules/stg09/flipper.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/flipper.c"

#include "src/smoke/smoke.h"

TEST(flipper_left_step_runs)
{
    smoke_run(flipper_left_step, 60);
}

TEST(flipper_right_step_runs)
{
    smoke_run(flipper_right_step, 60);
}

TEST(flipper_left_x_step_runs)
{
    smoke_run(flipper_left_x_step, 60);
}

TEST(flipper_right_x_step_runs)
{
    smoke_run(flipper_right_x_step, 60);
}
