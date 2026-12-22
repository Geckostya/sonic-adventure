/* modules/stg04/paternoster.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg04/paternoster.c"

#include "src/smoke/smoke.h"

TEST(paternoster_step_runs)
{
    fault_zeros = 1;
    smoke_run(paternoster_step, 60);
}
