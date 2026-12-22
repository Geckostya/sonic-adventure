/* modules/b_chaos7/boss.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/boss.c"

#include "src/smoke/smoke.h"

TEST(chaos7_boss_step_runs)
{
    smoke_run(chaos7_boss_step, 60);
}

TEST(chaos7_set_mode_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos7_set_mode(0);
    smoke_frames(60);
}

TEST(fun_0c916df8_runs)
{
    smoke_run(fun_0c916df8, 60);
}

TEST(chaos7_knock_player_back_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos7_knock_player_back();
    smoke_frames(60);
}
