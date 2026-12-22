/* modules/b_chaos6/boss.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos6/boss.c"

#include "src/smoke/smoke.h"

TEST(chaos6_create_runs)
{
    smoke_boot();
    chaos6_create();
    smoke_frames(60);
}

TEST(chaos6_bombs_paused_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos6_bombs_paused();
    smoke_frames(60);
}

TEST(chaos6_inhale_pull_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos6_inhale_pull(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(chaos6_set_mode_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos6_set_mode(0);
    smoke_frames(60);
}
