/* modules/adv0100/gunsight.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0100/gunsight.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_gunsight_step_runs)
{
    fault_zeros = 1;
    smoke_run(egg_carrier_gunsight_step, 60);
}
