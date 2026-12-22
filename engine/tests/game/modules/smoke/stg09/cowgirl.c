/* modules/stg09/cowgirl.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/cowgirl.c"

#include "src/smoke/smoke.h"

TEST(cowgirl_step_runs)
{
    fault_zeros = 1;
    smoke_run(cowgirl_step, 60);
}
