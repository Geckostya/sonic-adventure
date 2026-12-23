/* modules/stg09/loop.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/loop.c"

#include "src/smoke/smoke.h"

TEST(loop_step_runs)
{
    smoke_run(loop_step, 60);
}
