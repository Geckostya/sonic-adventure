/* modules/adv00/planets.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/planets.c"

#include "src/smoke/smoke.h"

TEST(planets_init_runs)
{
    fault_zeros = 1;
    smoke_run(planets_init, 60);
}
