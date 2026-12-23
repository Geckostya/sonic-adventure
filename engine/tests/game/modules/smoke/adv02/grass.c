/* modules/adv02/grass.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/grass.c"

#include "src/smoke/smoke.h"

TEST(grass_step_runs)
{
    smoke_run(grass_step, 60);
}

TEST(big_grass_step_runs)
{
    smoke_run(big_grass_step, 60);
}
