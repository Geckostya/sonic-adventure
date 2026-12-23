/* modules/stg06/talap_1.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/talap_1.c"

#include "src/smoke/smoke.h"

TEST(talap_1_start_runs)
{
    fault_zeros = 1;
    smoke_run(talap_1_start, 60);
}
