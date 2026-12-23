/* modules/stg09/pinball.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/pinball.c"

#include "src/smoke/smoke.h"

TEST(pinball_history_restore_runs)
{
    smoke_boot();
    pinball_history_restore();
    smoke_frames(60);
}

TEST(pinball_history_record_runs)
{
    smoke_boot();
    pinball_history_record();
    smoke_frames(60);
}

TEST(pinball_give_rings_runs)
{
    smoke_boot();
    pinball_give_rings(1);
    smoke_frames(60);
}

TEST(pinball_take_rings_runs)
{
    smoke_boot();
    pinball_take_rings(1);
    smoke_frames(60);
}

TEST(pinball_cap_speed_runs)
{
    smoke_boot();
    pinball_cap_speed(1.0F);
    smoke_frames(60);
}

TEST(pinball_player_speed_runs)
{
    smoke_boot();
    pinball_player_speed();
    smoke_frames(60);
}

TEST(pinball_act2_countdown0_step_runs)
{
    smoke_run(pinball_act2_countdown0_step, 60);
}

TEST(pinball_act2_countdown1_step_runs)
{
    smoke_run(pinball_act2_countdown1_step, 60);
}

TEST(pinball_act2_countdown2_step_runs)
{
    smoke_run(pinball_act2_countdown2_step, 60);
}

TEST(pinball_act2_countdown3_step_runs)
{
    smoke_run(pinball_act2_countdown3_step, 60);
}

TEST(pinball_act2_countdown4_step_runs)
{
    smoke_run(pinball_act2_countdown4_step, 60);
}

TEST(pinball_act2_countdown5_step_runs)
{
    smoke_run(pinball_act2_countdown5_step, 60);
}

TEST(pinball_act3_countdown0_step_runs)
{
    smoke_run(pinball_act3_countdown0_step, 60);
}

TEST(pinball_act3_countdown1_step_runs)
{
    smoke_run(pinball_act3_countdown1_step, 60);
}

TEST(pinball_act3_countdown2_step_runs)
{
    smoke_run(pinball_act3_countdown2_step, 60);
}

TEST(pinball_act3_countdown3_step_runs)
{
    smoke_run(pinball_act3_countdown3_step, 60);
}

TEST(start_shot_step_runs)
{
    smoke_run(start_shot_step, 60);
}
