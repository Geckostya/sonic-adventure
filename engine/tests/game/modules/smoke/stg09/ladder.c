/* modules/stg09/ladder.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/ladder.c"

#include "src/smoke/smoke.h"

TEST(ladder_step_runs)
{
    smoke_run(ladder_step, 60);
}
