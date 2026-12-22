/* modules/stg07/spikes.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/spikes.c"

#include "src/smoke/smoke.h"

TEST(spikes_step_runs)
{
    smoke_run(spikes_step, 60);
}
