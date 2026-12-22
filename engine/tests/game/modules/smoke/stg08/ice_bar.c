/* modules/stg08/ice_bar.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/ice_bar.c"

#include "src/smoke/smoke.h"

TEST(ice_bar_step_runs)
{
    smoke_run(ice_bar_step, 60);
}
