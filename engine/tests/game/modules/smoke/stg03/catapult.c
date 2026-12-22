/* modules/stg03/catapult.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg03/catapult.c"

#include "src/smoke/smoke.h"

TEST(catapult_step_runs)
{
    fault_zeros = 1;
    smoke_run(catapult_step, 60);
}
