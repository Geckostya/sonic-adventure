/* modules/b_chaos6/jets.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos6/jets.c"

#include "src/smoke/smoke.h"

TEST(chaos6_jets_step_runs)
{
    fault_zeros = 1;
    smoke_run(chaos6_jets_step, 60);
}

TEST(chaos6_tail_glow_start_runs)
{
    smoke_run(chaos6_tail_glow_start, 60);
}

TEST(chaos6_tail_glow_end_runs)
{
    smoke_boot();
    chaos6_tail_glow_end();
    smoke_frames(60);
}
