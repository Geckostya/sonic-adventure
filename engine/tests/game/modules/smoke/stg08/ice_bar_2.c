/* modules/stg08/ice_bar_2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/ice_bar_2.c"

#include "src/smoke/smoke.h"

TEST(ice_bar_2_step_runs)
{
    smoke_run(ice_bar_2_step, 60);
}
