/* modules/stg06/talap_0.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/talap_0.c"

#include "src/smoke/smoke.h"

TEST(talap_0_start_runs)
{
    fault_zeros = 1;
    smoke_run(talap_0_start, 60);
}
