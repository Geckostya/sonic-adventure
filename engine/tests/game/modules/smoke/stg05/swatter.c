/* modules/stg05/swatter.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/swatter.c"

#include "src/smoke/smoke.h"

TEST(swatter_step_runs)
{
    smoke_run(swatter_step, 60);
}
