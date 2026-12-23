/* modules/stg12/floating_island.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/floating_island.c"

#include "src/smoke/smoke.h"

TEST(floating_island_step_runs)
{
    smoke_run(floating_island_step, 60);
}

TEST(floating_island_carried_step_runs)
{
    smoke_run(floating_island_carried_step, 60);
}
