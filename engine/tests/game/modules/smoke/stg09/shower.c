/* modules/stg09/shower.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/shower.c"

#include "src/smoke/smoke.h"

TEST(shower_step_runs)
{
    fault_zeros = 1;
    smoke_run(shower_step, 60);
}
