/* modules/adv03/past.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/past.c"

#include "src/smoke/smoke.h"

TEST(past_step_runs)
{
    smoke_run(past_step, 60);
}

TEST(past_sky_step_runs)
{
    smoke_run(past_sky_step, 60);
}
