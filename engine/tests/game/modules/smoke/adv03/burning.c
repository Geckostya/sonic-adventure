/* modules/adv03/burning.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/burning.c"

#include "src/smoke/smoke.h"

TEST(burning_step_runs)
{
    smoke_run(burning_step, 60);
}
