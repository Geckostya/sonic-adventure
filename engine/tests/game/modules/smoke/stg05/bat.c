/* modules/stg05/bat.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/bat.c"

#include "src/smoke/smoke.h"

TEST(bat_step_runs)
{
    smoke_run(bat_step, 60);
}
