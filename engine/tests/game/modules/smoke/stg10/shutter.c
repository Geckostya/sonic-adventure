/* modules/stg10/shutter.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/shutter.c"

#include "src/smoke/smoke.h"

TEST(shutter_step_runs)
{
    smoke_run(shutter_step, 60);
}
