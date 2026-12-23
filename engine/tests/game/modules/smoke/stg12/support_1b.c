/* modules/stg12/support_1b.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/support_1b.c"

#include "src/smoke/smoke.h"

TEST(support_1b_step_runs)
{
    smoke_run(support_1b_step, 60);
}
