/* modules/adv02/dig_place_1.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/dig_place_1.c"

#include "src/smoke/smoke.h"

TEST(dig_place_1_step_runs)
{
    fault_zeros = 1;
    smoke_run(dig_place_1_step, 60);
}
