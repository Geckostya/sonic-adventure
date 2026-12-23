/* modules/b_chaos6/bomb.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos6/bomb.c"

#include "src/smoke/smoke.h"

TEST(chaos6_bomb_step_runs)
{
    fault_zeros = 1;
    smoke_run(chaos6_bomb_step, 60);
}

TEST(chaos6_bomb_ring_step_runs)
{
    fault_zeros = 1;
    smoke_run(chaos6_bomb_ring_step, 60);
}
