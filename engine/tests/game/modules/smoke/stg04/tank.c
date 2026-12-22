/* modules/stg04/tank.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg04/tank.c"

#include "src/smoke/smoke.h"

TEST(tank_step_runs)
{
    smoke_run(tank_step, 60);
}
