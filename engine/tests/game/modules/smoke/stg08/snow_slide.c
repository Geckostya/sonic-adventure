/* modules/stg08/snow_slide.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/snow_slide.c"

#include "src/smoke/smoke.h"

TEST(snow_slide_release_runs)
{
    smoke_boot();
    snow_slide_release();
    smoke_frames(60);
}

TEST(snow_slide_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_slide_step, 60);
}
