/* modules/adv00/street_light.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/street_light.c"

#include "src/smoke/smoke.h"

TEST(street_light_init_runs)
{
    fault_zeros = 1;
    smoke_run(street_light_init, 60);
}
