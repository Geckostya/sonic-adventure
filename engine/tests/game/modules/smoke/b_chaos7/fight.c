/* modules/b_chaos7/fight.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/fight.c"

#include "src/smoke/smoke.h"

TEST(fun_0c9170ba_runs)
{
    smoke_boot();
    fun_0c9170ba();
    smoke_frames(60);
}

TEST(chaos7_fade_start_runs)
{
    smoke_boot();
    chaos7_fade_start(0, 0, 0, 1, 0);
    smoke_frames(60);
}

TEST(chaos7_fight_step_runs)
{
    smoke_run(chaos7_fight_step, 60);
}

TEST(chaos7_place_boss_runs)
{
    smoke_boot();
    chaos7_place_boss(smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}

TEST(chaos7_run_start_runs)
{
    smoke_boot();
    chaos7_run_start();
    smoke_frames(60);
}

TEST(chaos7_run_end_runs)
{
    smoke_boot();
    chaos7_run_end();
    smoke_frames(60);
}

TEST(chaos7_run_open_runs)
{
    smoke_boot();
    chaos7_run_open(0);
    smoke_frames(60);
}
