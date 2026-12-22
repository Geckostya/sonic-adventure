/* modules/adv03/stairs.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/stairs.c"

#include "src/smoke/smoke.h"

TEST(pyramid_stairs_step_runs)
{
    smoke_run(pyramid_stairs_step, 60);
}

TEST(big_stairs_step_runs)
{
    smoke_run(big_stairs_step, 60);
}
