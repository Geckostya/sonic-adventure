/* modules/adv02/truck.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/truck.c"

#include "src/smoke/smoke.h"

TEST(truck_step_runs)
{
    fault_zeros = 1;
    smoke_run(truck_step, 60);
}
