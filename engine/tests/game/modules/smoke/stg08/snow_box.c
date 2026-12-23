/* modules/stg08/snow_box.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/snow_box.c"

#include "src/smoke/smoke.h"

TEST(snow_box_step_runs)
{
    smoke_run(snow_box_step, 60);
}
