/* modules/stg12/break_glass.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/break_glass.c"

#include "src/smoke/smoke.h"

TEST(break_glass_step_runs)
{
    smoke_run(break_glass_step, 60);
}
