/* modules/stg07/jump_stand.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/jump_stand.c"

#include "src/smoke/smoke.h"

TEST(jump_stand_step_runs)
{
    fault_zeros = 1;
    smoke_run(jump_stand_step, 60);
}
