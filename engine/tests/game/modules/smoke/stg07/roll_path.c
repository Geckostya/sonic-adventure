/* modules/stg07/roll_path.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/roll_path.c"

#include "src/smoke/smoke.h"

TEST(ruin_path_roll_step_runs)
{
    fault_zeros = 1;
    smoke_run(ruin_path_roll_step, 60);
}
