/* modules/stg01/dolphin.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/dolphin.c"

#include "src/smoke/smoke.h"

TEST(dolphin_step_runs)
{
    smoke_run(dolphin_step, 60);
}

TEST(dolphin_switch_step_runs)
{
    smoke_run(dolphin_switch_step, 60);
}
