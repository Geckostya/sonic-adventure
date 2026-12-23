/* modules/minicart/signboard.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/signboard.c"

#include "src/smoke/smoke.h"

TEST(signboard_1_step_runs)
{
    smoke_run(signboard_1_step, 60);
}

TEST(signboard_2_step_runs)
{
    smoke_run(signboard_2_step, 60);
}

TEST(signboard_3_step_runs)
{
    smoke_run(signboard_3_step, 60);
}

TEST(signboard_4_step_runs)
{
    smoke_run(signboard_4_step, 60);
}

TEST(signboard_5_step_runs)
{
    smoke_run(signboard_5_step, 60);
}
