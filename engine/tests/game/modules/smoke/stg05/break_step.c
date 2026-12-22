/* modules/stg05/break_step.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/break_step.c"

#include "src/smoke/smoke.h"

TEST(break_step_step_runs)
{
    smoke_run(break_step_step, 60);
}
