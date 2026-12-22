/* modules/stg06/collapse.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/collapse.c"

#include "src/smoke/smoke.h"

TEST(collapse_reset_runs)
{
    smoke_boot();
    collapse_reset();
    smoke_frames(60);
}

TEST(collapse_reached_runs)
{
    smoke_boot();
    collapse_reached(1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(collapse_step_runs)
{
    smoke_run(collapse_step, 60);
}
