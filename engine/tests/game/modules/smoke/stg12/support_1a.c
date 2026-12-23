/* modules/stg12/support_1a.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/support_1a.c"

#include "src/smoke/smoke.h"

TEST(support_1a_step_runs)
{
    smoke_run(support_1a_step, 60);
}
