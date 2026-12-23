/* modules/stg04/antenna.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/antenna.c"

#include "src/smoke/smoke.h"

TEST(antenna_step_runs)
{
    smoke_run(antenna_step, 60);
}
