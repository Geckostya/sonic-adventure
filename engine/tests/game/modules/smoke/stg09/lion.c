/* modules/stg09/lion.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/lion.c"

#include "src/smoke/smoke.h"

TEST(lion_step_runs)
{
    fault_zeros = 1;
    smoke_run(lion_step, 60);
}
