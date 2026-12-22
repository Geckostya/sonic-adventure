/* modules/stg05/e104.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/e104.c"

#include "src/smoke/smoke.h"

TEST(e104_step_runs)
{
    fault_zeros = 1;
    smoke_run(e104_step, 60);
}
