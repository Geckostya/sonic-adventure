/* modules/stg08/pillars.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/pillars.c"

#include "src/smoke/smoke.h"

TEST(icecap_pillar_1b_step_runs)
{
    smoke_run(icecap_pillar_1b_step, 60);
}

TEST(icecap_pillar_c_step_runs)
{
    smoke_run(icecap_pillar_c_step, 60);
}

TEST(icecap_pillar_10c_step_runs)
{
    fault_zeros = 1;
    smoke_run(icecap_pillar_10c_step, 60);
}
