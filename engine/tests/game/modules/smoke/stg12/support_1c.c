/* modules/stg12/support_1c.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/support_1c.c"

#include "src/smoke/smoke.h"

TEST(support_1c_step_runs)
{
    smoke_run(support_1c_step, 60);
}
