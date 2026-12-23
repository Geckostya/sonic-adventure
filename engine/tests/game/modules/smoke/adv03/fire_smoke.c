/* modules/adv03/fire_smoke.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/fire_smoke.c"

#include "src/smoke/smoke.h"

TEST(fire_smoke_step_runs)
{
    smoke_run(fire_smoke_step, 60);
}
