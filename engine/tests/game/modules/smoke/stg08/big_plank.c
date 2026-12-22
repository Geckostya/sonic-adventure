/* modules/stg08/big_plank.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/big_plank.c"

#include "src/smoke/smoke.h"

TEST(big_plank_step_runs)
{
    smoke_run(big_plank_step, 60);
}
