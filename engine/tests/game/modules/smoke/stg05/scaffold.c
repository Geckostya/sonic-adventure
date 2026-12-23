/* modules/stg05/scaffold.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/scaffold.c"

#include "src/smoke/smoke.h"

TEST(scaffold_step_runs)
{
    fault_zeros = 1;
    smoke_run(scaffold_step, 60);
}
