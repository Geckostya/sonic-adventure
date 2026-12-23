/* modules/b_egm1/wreck.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm1/wreck.c"

#include "src/smoke/smoke.h"

TEST(wreck_smoke_create_runs)
{
    smoke_boot();
    wreck_smoke_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(wreck_smoke_set_mode_runs)
{
    fault_zeros = 1;
    smoke_boot();
    wreck_smoke_set_mode(0);
    smoke_frames(60);
}

TEST(wreck_reset_runs)
{
    smoke_run(wreck_reset, 60);
}

TEST(wreck_step_runs)
{
    smoke_boot();
    wreck_step(smoke_placed(smoke_idle), smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}
