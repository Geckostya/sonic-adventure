/* modules/stg05/relay.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/relay.c"

#include "src/smoke/smoke.h"

TEST(relay_step_runs)
{
    fault_zeros = 1;
    smoke_run(relay_step, 60);
}
