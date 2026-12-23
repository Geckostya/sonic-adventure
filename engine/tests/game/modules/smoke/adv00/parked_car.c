/* modules/adv00/parked_car.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/parked_car.c"

#include "src/smoke/smoke.h"

TEST(parked_car_init_runs)
{
    fault_zeros = 1;
    smoke_run(parked_car_init, 60);
}
