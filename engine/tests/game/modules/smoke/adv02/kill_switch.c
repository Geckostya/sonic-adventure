/* modules/adv02/kill_switch.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/kill_switch.c"

#include "src/smoke/smoke.h"

TEST(kill_switch_step_runs)
{
    smoke_run(kill_switch_step, 60);
}
