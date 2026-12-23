/* modules/stg08/ice.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/ice.c"

#include "src/smoke/smoke.h"

TEST(icecap_ice_1_step_runs)
{
    smoke_run(icecap_ice_1_step, 60);
}

TEST(icecap_ice_1_breakable_step_runs)
{
    smoke_run(icecap_ice_1_breakable_step, 60);
}

TEST(icecap_ice_2_step_runs)
{
    smoke_run(icecap_ice_2_step, 60);
}

TEST(icecap_ice_2_breakable_step_runs)
{
    smoke_run(icecap_ice_2_breakable_step, 60);
}

TEST(icecap_ice_3_step_runs)
{
    smoke_run(icecap_ice_3_step, 60);
}

TEST(icecap_ice_3_breakable_step_runs)
{
    smoke_run(icecap_ice_3_breakable_step, 60);
}
