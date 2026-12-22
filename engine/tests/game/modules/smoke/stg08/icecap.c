/* modules/stg08/icecap.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/icecap.c"

#include "src/smoke/smoke.h"

TEST(icecap_step_runs)
{
    smoke_run(icecap_step, 60);
}

TEST(icecap_sky_step_runs)
{
    smoke_run(icecap_sky_step, 60);
}
