/* modules/sboard/sky.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/sky.c"

#include "src/smoke/smoke.h"

TEST(sunaboard_sky_step_runs)
{
    smoke_run(sunaboard_sky_step, 60);
}
