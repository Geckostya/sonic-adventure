/* modules/stg04/arcade.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/arcade.c"

#include "src/smoke/smoke.h"

TEST(arcade_1_step_runs)
{
    smoke_run(arcade_1_step, 60);
}

TEST(arcade_2_step_runs)
{
    smoke_run(arcade_2_step, 60);
}

TEST(arcade_3_step_runs)
{
    smoke_run(arcade_3_step, 60);
}
