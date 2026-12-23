/* modules/stg03/cycle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg03/cycle.c"

#include "src/smoke/smoke.h"

TEST(twinkle_cycle_step_runs)
{
    smoke_run(twinkle_cycle_step, 60);
}
