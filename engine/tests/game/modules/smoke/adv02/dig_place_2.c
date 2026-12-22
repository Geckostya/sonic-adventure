/* modules/adv02/dig_place_2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/dig_place_2.c"

#include "src/smoke/smoke.h"

TEST(dig_place_2_step_runs)
{
    fault_zeros = 1;
    smoke_run(dig_place_2_step, 60);
}
