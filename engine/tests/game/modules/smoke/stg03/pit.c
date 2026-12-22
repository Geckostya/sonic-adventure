/* modules/stg03/pit.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg03/pit.c"

#include "src/smoke/smoke.h"

TEST(pit_step_runs)
{
    fault_zeros = 1;
    smoke_run(pit_step, 60);
}
