/* modules/adv00/pool_chair.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/pool_chair.c"

#include "src/smoke/smoke.h"

TEST(pool_chair_init_runs)
{
    smoke_run(pool_chair_init, 60);
}
