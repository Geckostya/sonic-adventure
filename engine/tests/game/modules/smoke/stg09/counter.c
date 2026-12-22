/* modules/stg09/counter.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/counter.c"

#include "src/smoke/smoke.h"

TEST(counter_set_runs)
{
    smoke_boot();
    counter_set(0, 0);
    smoke_frames(60);
}

TEST(counter_get_runs)
{
    smoke_boot();
    counter_get(0);
    smoke_frames(60);
}

TEST(counter_step_runs)
{
    fault_zeros = 1;
    smoke_run(counter_step, 60);
}
