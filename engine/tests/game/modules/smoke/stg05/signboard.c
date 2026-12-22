/* modules/stg05/signboard.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/signboard.c"

#include "src/smoke/smoke.h"

TEST(mountain_signboard_step_runs)
{
    smoke_run(mountain_signboard_step, 60);
}
