/* modules/stg10/gacha_machine.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/gacha_machine.c"

#include "src/smoke/smoke.h"

TEST(gacha_machine_step_runs)
{
    smoke_run(gacha_machine_step, 60);
}

TEST(gacha_shooter_step_runs)
{
    smoke_run(gacha_shooter_step, 60);
}
