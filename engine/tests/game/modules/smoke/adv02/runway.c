/* modules/adv02/runway.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/runway.c"

#include "src/smoke/smoke.h"

TEST(runway_step_runs)
{
    fault_zeros = 1;
    smoke_run(runway_step, 60);
}
