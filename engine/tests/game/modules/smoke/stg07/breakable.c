/* modules/stg07/breakable.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/breakable.c"

#include "src/smoke/smoke.h"

TEST(ruin_breakable_step_runs)
{
    smoke_run(ruin_breakable_step, 60);
}
