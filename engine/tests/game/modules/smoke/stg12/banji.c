/* modules/stg12/banji.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/banji.c"

#include "src/smoke/smoke.h"

TEST(banji_step_runs)
{
    smoke_run(banji_step, 60);
}
