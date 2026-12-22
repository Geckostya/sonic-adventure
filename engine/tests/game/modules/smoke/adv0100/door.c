/* modules/adv0100/door.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0100/door.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_door_step_runs)
{
    fault_zeros = 1;
    smoke_run(egg_carrier_door_step, 60);
}

TEST(egg_carrier_doors_step_runs)
{
    fault_zeros = 1;
    smoke_run(egg_carrier_doors_step, 60);
}
