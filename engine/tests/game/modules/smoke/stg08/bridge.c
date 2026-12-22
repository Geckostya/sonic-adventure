/* modules/stg08/bridge.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/bridge.c"

#include "src/smoke/smoke.h"

TEST(icecap_bridge_step_runs)
{
    smoke_run(icecap_bridge_step, 60);
}

TEST(icecap_bridge_2_step_runs)
{
    smoke_run(icecap_bridge_2_step, 60);
}
