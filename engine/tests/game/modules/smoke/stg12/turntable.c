/* modules/stg12/turntable.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/turntable.c"

#include "src/smoke/smoke.h"

TEST(turntable_step_runs)
{
    smoke_run(turntable_step, 60);
}
