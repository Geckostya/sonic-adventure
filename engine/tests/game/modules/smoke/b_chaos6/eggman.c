/* modules/b_chaos6/eggman.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos6/eggman.c"

#include "src/smoke/smoke.h"

TEST(chaos6_eggman_step_runs)
{
    fault_zeros = 1;
    smoke_run(chaos6_eggman_step, 60);
}

TEST(chaos6_eggman_drop_bomb_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos6_eggman_drop_bomb();
    smoke_frames(60);
}
