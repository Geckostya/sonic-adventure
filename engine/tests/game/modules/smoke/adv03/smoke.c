/* modules/adv03/smoke.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/smoke.c"

#include "src/smoke/smoke.h"

TEST(past_smoke_step_runs)
{
    smoke_run(past_smoke_step, 60);
}
