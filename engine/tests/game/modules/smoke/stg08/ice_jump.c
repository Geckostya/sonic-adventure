/* modules/stg08/ice_jump.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/ice_jump.c"

#include "src/smoke/smoke.h"

TEST(ice_jump_step_runs)
{
    smoke_run(ice_jump_step, 60);
}
