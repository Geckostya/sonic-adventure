/* modules/stg10/zero_box.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/zero_box.c"

#include "src/smoke/smoke.h"

TEST(zero_appear_box_step_runs)
{
    smoke_run(zero_appear_box_step, 60);
}

TEST(zero_kill_box_step_runs)
{
    smoke_run(zero_kill_box_step, 60);
}
