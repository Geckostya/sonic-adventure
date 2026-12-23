/* modules/stg12/glow.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/glow.c"

#include "src/smoke/smoke.h"

TEST(shelter_glow_step_runs)
{
    smoke_run(shelter_glow_step, 60);
}
