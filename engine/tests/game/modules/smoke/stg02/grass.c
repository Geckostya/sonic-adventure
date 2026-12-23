/* modules/stg02/grass.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/grass.c"

#include "src/smoke/smoke.h"

TEST(windy_grass_step_runs)
{
    smoke_run(windy_grass_step, 60);
}
