/* modules/stg05/hammer.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/hammer.c"

#include "src/smoke/smoke.h"

TEST(hammer_step_runs)
{
    smoke_run(hammer_step, 60);
}
