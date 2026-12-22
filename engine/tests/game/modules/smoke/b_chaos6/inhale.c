/* modules/b_chaos6/inhale.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos6/inhale.c"

#include "src/smoke/smoke.h"

TEST(chaos6_inhale_step_runs)
{
    fault_zeros = 1;
    smoke_run(chaos6_inhale_step, 60);
}

TEST(chaos6_inhale_reset_runs)
{
    smoke_boot();
    chaos6_inhale_reset();
    smoke_frames(60);
}
