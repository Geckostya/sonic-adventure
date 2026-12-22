/* modules/stg04/searchlight.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/searchlight.c"

#include "src/smoke/smoke.h"

TEST(searchlight_step_runs)
{
    fault_zeros = 1;
    smoke_run(searchlight_step, 60);
}
