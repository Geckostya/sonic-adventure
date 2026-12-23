/* modules/stg06/aclift.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/aclift.c"

#include "src/smoke/smoke.h"

TEST(aclift_step_runs)
{
    fault_zeros = 1;
    smoke_run(aclift_step, 60);
}
