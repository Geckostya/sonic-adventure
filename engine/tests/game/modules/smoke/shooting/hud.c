/* modules/shooting/hud.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/hud.c"

#include "src/smoke/smoke.h"

TEST(shooting_hud_step_runs)
{
    smoke_run(shooting_hud_step, 60);
}

TEST(shooting_score_hit_runs)
{
    fault_zeros = 1;
    smoke_boot();
    shooting_score_hit(0, smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(shooting_count_hit_runs)
{
    smoke_boot();
    shooting_count_hit();
    smoke_frames(60);
}

TEST(shooting_time_bonus_runs)
{
    smoke_boot();
    shooting_time_bonus(1);
    smoke_frames(60);
}
