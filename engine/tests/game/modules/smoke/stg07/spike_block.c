/* modules/stg07/spike_block.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/spike_block.c"

#include "src/smoke/smoke.h"

TEST(spike_block_up_down_step_runs)
{
    smoke_run(spike_block_up_down_step, 60);
}

TEST(spike_block_down_step_runs)
{
    smoke_run(spike_block_down_step, 60);
}
