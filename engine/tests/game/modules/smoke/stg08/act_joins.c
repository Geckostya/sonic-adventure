/* modules/stg08/act_joins.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/act_joins.c"

#include "src/smoke/smoke.h"

TEST(icecap_act23_join_step_runs)
{
    smoke_run(icecap_act23_join_step, 60);
}

TEST(icecap_act12_join_step_runs)
{
    smoke_run(icecap_act12_join_step, 60);
}
