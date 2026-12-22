/* modules/stg12/drum_can.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/drum_can.c"

#include "src/smoke/smoke.h"

TEST(drum_can_step_runs)
{
    smoke_run(drum_can_step, 60);
}
