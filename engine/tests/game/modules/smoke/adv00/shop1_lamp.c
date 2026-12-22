/* modules/adv00/shop1_lamp.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/shop1_lamp.c"

#include "src/smoke/smoke.h"

TEST(shop1_lamp_step_runs)
{
    fault_zeros = 1;
    smoke_run(shop1_lamp_step, 60);
}
