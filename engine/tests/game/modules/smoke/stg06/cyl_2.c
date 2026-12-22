/* modules/stg06/cyl_2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/cyl_2.c"

#include "src/smoke/smoke.h"

TEST(cyl_2_start_runs)
{
    fault_zeros = 1;
    smoke_run(cyl_2_start, 60);
}
