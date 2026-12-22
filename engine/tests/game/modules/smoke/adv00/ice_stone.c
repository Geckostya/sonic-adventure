/* modules/adv00/ice_stone.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/ice_stone.c"

#include "src/smoke/smoke.h"

TEST(ice_stone_init_runs)
{
    smoke_run(ice_stone_init, 60);
}
