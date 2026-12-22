/* modules/stg05/flame_skull.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/flame_skull.c"

#include "src/smoke/smoke.h"

TEST(flame_skull_step_runs)
{
    smoke_run(flame_skull_step, 60);
}
