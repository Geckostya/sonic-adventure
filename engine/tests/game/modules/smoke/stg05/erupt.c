/* modules/stg05/erupt.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/erupt.c"

#include "src/smoke/smoke.h"

TEST(erupt_step_runs)
{
    smoke_run(erupt_step, 60);
}
