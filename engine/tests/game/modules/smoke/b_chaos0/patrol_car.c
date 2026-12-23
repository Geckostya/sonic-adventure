/* modules/b_chaos0/patrol_car.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos0/patrol_car.c"

#include "src/smoke/smoke.h"

TEST(chaos0_patrol_car_step_runs)
{
    fault_zeros = 1;
    smoke_run(chaos0_patrol_car_step, 60);
}
