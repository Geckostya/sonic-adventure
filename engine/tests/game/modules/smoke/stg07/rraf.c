/* modules/stg07/rraf.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg07/rraf.c"

#include "src/smoke/smoke.h"

TEST(rraf_step_runs)
{
    fault_zeros = 1;
    smoke_run(rraf_step, 60);
}
