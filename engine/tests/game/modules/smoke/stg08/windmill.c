/* modules/stg08/windmill.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/windmill.c"

#include "src/smoke/smoke.h"

TEST(windmill_step_runs)
{
    fault_zeros = 1;
    smoke_run(windmill_step, 60);
}
