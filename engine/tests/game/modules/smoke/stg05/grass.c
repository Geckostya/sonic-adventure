/* modules/stg05/grass.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/grass.c"

#include "src/smoke/smoke.h"

TEST(mountain_grass_step_runs)
{
    smoke_run(mountain_grass_step, 60);
}
