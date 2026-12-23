/* modules/adv0100/search_light.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0100/search_light.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_search_light_step_runs)
{
    smoke_run(egg_carrier_search_light_step, 60);
}
