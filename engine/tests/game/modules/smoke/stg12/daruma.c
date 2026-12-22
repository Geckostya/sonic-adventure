/* modules/stg12/daruma.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/daruma.c"

#include "src/smoke/smoke.h"

TEST(daruma_step_runs)
{
    fault_zeros = 1;
    smoke_run(daruma_step, 60);
}
