/* modules/stg02/e103.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/e103.c"

#include "src/smoke/smoke.h"

TEST(e103_start_runs)
{
    fault_zeros = 1;
    smoke_run(e103_start, 60);
}
