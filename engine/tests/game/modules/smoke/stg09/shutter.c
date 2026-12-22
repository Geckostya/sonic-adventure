/* modules/stg09/shutter.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/shutter.c"

#include "src/smoke/smoke.h"

TEST(shutter_step_runs)
{
    smoke_run(shutter_step, 60);
}

TEST(shutter_tall_step_runs)
{
    smoke_run(shutter_tall_step, 60);
}
