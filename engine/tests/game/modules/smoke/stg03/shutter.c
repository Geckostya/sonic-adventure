/* modules/stg03/shutter.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg03/shutter.c"

#include "src/smoke/smoke.h"

TEST(twinkle_shutter_step_runs)
{
    smoke_run(twinkle_shutter_step, 60);
}
