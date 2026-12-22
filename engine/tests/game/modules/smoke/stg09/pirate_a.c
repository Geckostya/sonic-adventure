/* modules/stg09/pirate_a.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/pirate_a.c"

#include "src/smoke/smoke.h"

TEST(pirate_a_step_runs)
{
    fault_zeros = 1;
    smoke_run(pirate_a_step, 60);
}

TEST(pirate_halfway_runs)
{
    fault_zeros = 1;
    smoke_boot();
    pirate_halfway(smoke_placed(smoke_idle), (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
