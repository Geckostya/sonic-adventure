/* modules/adv02/egg.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/egg.c"

#include "src/smoke/smoke.h"

TEST(egg_step_runs)
{
    smoke_run(egg_step, 60);
}
