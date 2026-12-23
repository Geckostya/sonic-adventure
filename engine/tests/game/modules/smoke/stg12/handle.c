/* modules/stg12/handle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/handle.c"

#include "src/smoke/smoke.h"

TEST(handle_step_runs)
{
    smoke_run(handle_step, 60);
}

TEST(handle_get_turns_runs)
{
    smoke_boot();
    handle_get_turns(0, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
